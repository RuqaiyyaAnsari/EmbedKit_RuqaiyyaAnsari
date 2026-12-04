#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stddef.h>

#define SOF_BYTE        0xAAU
#define MAX_PAYLOAD     16U
#define TIMEOUT_MS      50U
#define NO_TIMEOUT      0U

#define FRAME_OK         1
#define IN_PROGRESS      0
#define CHECKSUM_ERROR  -1
#define TIMEOUT_ERROR   -2

typedef enum {
    STATE_WAIT_SOF,
    STATE_CMD,
    STATE_LEN,
    STATE_PAYLOAD,
    STATE_CHECKSUM
} ParserState;

typedef struct {
    ParserState state;
    uint8_t cmd;
    uint8_t len;
    uint8_t index;
    uint8_t checksum;
    uint8_t payload[MAX_PAYLOAD];
    uint32_t last_byte_time;
    uint32_t timeout_ms;
} UartParser;


// Reset parser to wait for the next frame 
static void parser_reset(UartParser *p)
{
    p->state = STATE_WAIT_SOF;
    p->index = 0U;
    p->checksum = 0U;
}


//Initialize parser 
static void parser_init(UartParser *p, uint32_t timeout_ms)
{
    memset(p, 0, sizeof(*p));
    p->timeout_ms = timeout_ms;
    parser_reset(p);
}


//Process one received byte 
static int uart_parser_feed_byte(UartParser *p,
                                 uint8_t byte,
                                 uint32_t time_ms)
{
     //Check timeout before processing the incoming byte 
    if ((p->state != STATE_WAIT_SOF) &&
        (p->timeout_ms != NO_TIMEOUT))
    {
        if ((uint32_t)(time_ms - p->last_byte_time) > p->timeout_ms)
        {
            parser_reset(p);
            return TIMEOUT_ERROR;
        }
    }

    switch (p->state)
    {
        case STATE_WAIT_SOF:

            if (byte == SOF_BYTE)
            {
                p->state = STATE_CMD;
                p->last_byte_time = time_ms;
            }
            break;


        case STATE_CMD:

            p->cmd = byte;
            p->checksum = byte;
            p->last_byte_time = time_ms;
            p->state = STATE_LEN;
            break;


        case STATE_LEN:

            p->len = byte;
            p->checksum ^= byte;
            p->index = 0U;
            p->last_byte_time = time_ms;

            ///Bad length, using -1 because no separate error code is defined 
            if (p->len > MAX_PAYLOAD)
            {
                parser_reset(p);
                return CHECKSUM_ERROR;
            }

            if (p->len == 0U)
            {
                p->state = STATE_CHECKSUM;
            }
            else
            {
                p->state = STATE_PAYLOAD;
            }
            break;


        case STATE_PAYLOAD:

            p->payload[p->index] = byte;
            p->checksum ^= byte;
            p->index++;
            p->last_byte_time = time_ms;

            if (p->index >= p->len)
            {
                p->state = STATE_CHECKSUM;
            }
            break;


        case STATE_CHECKSUM:

            p->last_byte_time = time_ms;

            if (byte == p->checksum)
            {
                parser_reset(p);
                return FRAME_OK;
            }
            else
            {
                parser_reset(p);
                return CHECKSUM_ERROR;
            }


        default:

            parser_reset(p);
            break;
    }

    return IN_PROGRESS;
}


//Result
static void print_result(int result, UartParser *p)
{
    if (result == FRAME_OK)
    {
        size_t j;

        printf("FRAME OK CMD=0x%02X LEN=%u PAYLOAD=[",
               (unsigned)p->cmd, (unsigned)p->len);

        for (j = 0U; j < p->len; j++)
        {
            printf("%s%02X",
                   (j == 0U) ? "" : " ",
                   (unsigned)p->payload[j]);
        }

        printf("]\n");
    }
    else if (result == CHECKSUM_ERROR)
    {
        printf("CHECKSUM ERROR\n");
    }
    else if (result == TIMEOUT_ERROR)
    {
        printf("TIMEOUT ERROR\n");
    }
}


//Feed bytes one by one into the parser 
static void feed_stream(UartParser *p,
                        const uint8_t *bytes,
                        const uint32_t *times,
                        size_t count)
{
    size_t i;

    for (i = 0U; i < count; i++)
    {
        uint32_t gap = 0U;
        int result;

        if (p->state != STATE_WAIT_SOF)
        {
            gap = (uint32_t)(times[i] - p->last_byte_time);
        }

        printf("t=%2lums byte=0x%02X -> ",
               (unsigned long)times[i], (unsigned)bytes[i]);

        result = uart_parser_feed_byte(p, bytes[i], times[i]);

        if (result == TIMEOUT_ERROR)
        {
            printf("TIMEOUT (%lums gap > %lums) -- parser reset\n",
                   (unsigned long)gap,
                   (unsigned long)p->timeout_ms);

            /* Byte was not used, so feed it again */
            printf("t=%2lums byte=0x%02X -> ",
                   (unsigned long)times[i], (unsigned)bytes[i]);

            result = uart_parser_feed_byte(p, bytes[i], times[i]);

            if (result == IN_PROGRESS)
            {
                printf("receiving... (re-fed after reset)\n");
                continue;
            }
        }

        if (result == IN_PROGRESS)
        {
            printf("receiving...\n");
        }
        else
        {
            print_result(result, p);
        }
    }
}


//Test 1: Clean frame reception 
static void test_clean_frame(void)
{
    UartParser parser;

    //Checksum: 0x01 ^ 0x03 ^ 0x10 ^ 0x20 ^ 0x30 = 0x02
    const uint8_t bytes[] = {
        0xAA, 0x01, 0x03, 0x10, 0x20, 0x30, 0x02
    };

    const uint32_t times[] = {
        0, 5, 10, 15, 20, 25, 30
    };

    printf("\n--------- TEST 1: CLEAN FRAME ---------\n");

    parser_init(&parser, TIMEOUT_MS);

    feed_stream(&parser, bytes, times,
                sizeof(bytes) / sizeof(bytes[0]));
}


//Test 2: Timeout and recovery 
static void test_timeout_recovery(void)
{
    UartParser parser;

    //Recovery frame checksum: 0x05 ^ 0x01 ^ 0x7F = 0x7B
    const uint8_t bytes[] = {
        0xAA, 0x01, 0x03, 0x10,
        0xAA, 0x05, 0x01, 0x7F, 0x7B
    };

    const uint32_t times[] = {
        0, 5, 10, 15,
        200, 205, 210, 215, 220
    };

    printf("\n--------- TEST 2: TIMEOUT AND RECOVERY ---------\n");

    parser_init(&parser, TIMEOUT_MS);

    feed_stream(&parser, bytes, times,
                sizeof(bytes) / sizeof(bytes[0]));
}


//Test 3: Two back-to-back frames 
static void test_back_to_back_frames(void)
{
    UartParser parser;

    //Frame checksums: 0x57 and 0x17 
    const uint8_t bytes[] = {
        0xAA, 0x03, 0x01, 0x55, 0x57,
        0xAA, 0x04, 0x02, 0xAA, 0xBB, 0x17
    };

    const uint32_t times[] = {
        0, 5, 10, 15, 20,
        25, 30, 35, 40, 45, 50
    };

    printf("\n--------- TEST 3: BACK-TO-BACK FRAMES ---------\n");

    parser_init(&parser, TIMEOUT_MS);

    feed_stream(&parser, bytes, times,
                sizeof(bytes) / sizeof(bytes[0]));
}


//Test 4: Timeout disabled
static void test_timeout_disabled(void)
{
    UartParser parser;

    const uint8_t bytes[] = {
        0xAA, 0x01, 0x03, 0x10,
        0xAA, 0x05, 0x01, 0x7F, 0x7B
    };

    const uint32_t times[] = {
        0, 5, 10, 15,
        200, 205, 210, 215, 220
    };

    printf("\n--------- TEST 4: TIMEOUT DISABLED ---------\n");

    parser_init(&parser, NO_TIMEOUT);

    feed_stream(&parser, bytes, times,
                sizeof(bytes) / sizeof(bytes[0]));

    printf("Different from Test 2: no timeout, so checksum error\n\n");
}


int main(void)
{
    test_clean_frame();
    test_timeout_recovery();
    test_back_to_back_frames();
    test_timeout_disabled();

    return 0;
}
