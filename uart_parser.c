
#include <stdio.h>
#include <stdint.h>
#include <string.h>

/* Protocol constants */
#define SOF_BYTE             0xAA
#define MAX_PAYLOAD_SIZE     16
#define DEFAULT_TIMEOUT_MS   50

/* Parser return codes */
#define PARSER_SUCCESS         1
#define PARSER_IN_PROGRESS     0
#define PARSER_CHECKSUM_ERROR (-1)
#define PARSER_TIMEOUT        (-2)
#define PARSER_INVALID_LENGTH (-3)

/* Parser states */
typedef enum
{
    WAIT_FOR_SOF,
    RECEIVE_CMD,
    RECEIVE_LEN,
    RECEIVE_PAYLOAD,
    RECEIVE_CHECKSUM

} ParserState;

/* UART parser structure */
typedef struct
{
    ParserState state;

    uint8_t cmd;
    uint8_t len;
    uint8_t payload[MAX_PAYLOAD_SIZE];

    uint8_t payload_index;
    uint8_t checksum;

    uint32_t last_byte_time;
    uint32_t timeout_ms;

} UART_Parser;


/* Reset parser to initial state */
void UART_Parser_Reset(UART_Parser *parser)
{
    parser->state = WAIT_FOR_SOF;

    parser->cmd = 0;
    parser->len = 0;

    memset(parser->payload, 0, MAX_PAYLOAD_SIZE);

    parser->payload_index = 0;
    parser->checksum = 0;

    parser->last_byte_time = 0;
}


/* Initialize parser */
void UART_Parser_Init(UART_Parser *parser, uint32_t timeout_ms)
{
    parser->timeout_ms = timeout_ms;

    UART_Parser_Reset(parser);
}


/* Calculate XOR checksum */
uint8_t UART_Parser_CalculateChecksum(const UART_Parser *parser)
{
    uint8_t checksum;
    uint8_t i;

    checksum = parser->cmd ^ parser->len;

    for (i = 0; i < parser->len; i++)
    {
        checksum ^= parser->payload[i];
    }

    return checksum;
}


/* Feed one byte to the parser */
int UART_Parser_FeedByte(
    UART_Parser *parser,
    uint8_t byte,
    uint32_t timestamp)
{
    /* Check inter-byte timeout before processing current byte */
    if ((parser->state != WAIT_FOR_SOF) &&
        (parser->timeout_ms != 0U))
    {
        if ((timestamp - parser->last_byte_time) >
            parser->timeout_ms)
        {
            UART_Parser_Reset(parser);

            return PARSER_TIMEOUT;
        }
    }

    switch (parser->state)
    {
        case WAIT_FOR_SOF:

            if (byte == SOF_BYTE)
            {
                parser->state = RECEIVE_CMD;
            }
            else
            {
                /* Ignore bytes until SOF is received */
                return PARSER_IN_PROGRESS;
            }

            break;


        case RECEIVE_CMD:

            parser->cmd = byte;
            parser->state = RECEIVE_LEN;

            break;


        case RECEIVE_LEN:

            parser->len = byte;

            if (parser->len > MAX_PAYLOAD_SIZE)
            {
                UART_Parser_Reset(parser);
                return PARSER_INVALID_LENGTH;
            }

            if (parser->len == 0U)
            {
                parser->state = RECEIVE_CHECKSUM;
            }
            else
            {
                parser->state = RECEIVE_PAYLOAD;
            }

            break;


        case RECEIVE_PAYLOAD:

            parser->payload[parser->payload_index] = byte;
            parser->payload_index++;

            if (parser->payload_index >= parser->len)
            {
                parser->state = RECEIVE_CHECKSUM;
            }

            break;


        case RECEIVE_CHECKSUM:

            parser->checksum =
                UART_Parser_CalculateChecksum(parser);

            if (byte == parser->checksum)
            {
                printf("\nFRAME OK CMD=0x%02X LEN=%u PAYLOAD=[",
                       (unsigned int)parser->cmd,
                       (unsigned int)parser->len);

                for (uint8_t i = 0; i < parser->len; i++)
                {
                    printf("%02X", (unsigned int)parser->payload[i]);

                    if (i < parser->len - 1U)
                    {
                        printf(" ");
                    }
                }

                printf("]\n");

                UART_Parser_Reset(parser);

                return PARSER_SUCCESS;
            }
            else
            {
                UART_Parser_Reset(parser);

                return PARSER_CHECKSUM_ERROR;
            }


        default:

            UART_Parser_Reset(parser);

            return PARSER_IN_PROGRESS;
    }

    /* Update timestamp after processing the byte */
    parser->last_byte_time = timestamp;

    return PARSER_IN_PROGRESS;
}


/* Feed multiple bytes to the parser */
void UART_Parser_FeedBuffer(
    UART_Parser *parser,
    const uint8_t *data,
    const uint32_t *timestamps,
    size_t count)
{
    size_t i;
    int result;

    uint32_t previous_byte_time;
    uint32_t gap;

    for (i = 0; i < count; i++)
    {
        /* Save timestamp before FeedByte, as timeout resets it */
        previous_byte_time = parser->last_byte_time;

        result = UART_Parser_FeedByte(
            parser,
            data[i],
            timestamps[i]
        );

        /* If timeout occurs, report it and retry the same byte */
        if (result == PARSER_TIMEOUT)
        {
            gap = timestamps[i] - previous_byte_time;

            printf("t=%3u ms byte=0x%02X -> TIMEOUT "
                   "(%u ms gap > %u ms) -- parser reset\n",
                   (unsigned int)timestamps[i],
                   (unsigned int)data[i],
                   (unsigned int)gap,
                   (unsigned int)parser->timeout_ms);

            /* Re-feed the current byte after parser reset */
            result = UART_Parser_FeedByte(
                parser,
                data[i],
                timestamps[i]
            );
        }

        /* Display parser result */
        if (result == PARSER_SUCCESS)
        {
            printf("t=%3u ms byte=0x%02X -> FRAME OK\n",
                   (unsigned int)timestamps[i],
                   (unsigned int)data[i]);
        }
        else if (result == PARSER_CHECKSUM_ERROR)
        {
            printf("t=%3u ms byte=0x%02X -> CHECKSUM ERROR\n",
                   (unsigned int)timestamps[i],
                   (unsigned int)data[i]);
        }
        else if (result == PARSER_INVALID_LENGTH)
        {
            printf("t=%3u ms byte=0x%02X -> INVALID LENGTH\n",
                   (unsigned int)timestamps[i],
                   (unsigned int)data[i]);
        }
        else if (result == PARSER_IN_PROGRESS)
        {
            printf("t=%3u ms byte=0x%02X -> receiving...\n",
                   (unsigned int)timestamps[i],
                   (unsigned int)data[i]);
        }
    }
}


int main(void)
{
    UART_Parser parser;

    /* Test 1: Clean valid frame */
    {
        const uint8_t data[] =
        {
            0xAA, 0x01, 0x03,
            0x10, 0x20, 0x30, 0x02
        };

        const uint32_t timestamps[] =
        {
            0, 5, 10, 15, 20, 25, 30
        };

        printf("\n========== TEST 1: CLEAN FRAME ==========\n");

        UART_Parser_Init(&parser, DEFAULT_TIMEOUT_MS);

        UART_Parser_FeedBuffer(
            &parser,
            data,
            timestamps,
            sizeof(data) / sizeof(data[0])
        );
    }


    /* Test 2: Timeout and recovery */
    {
        const uint8_t data[] =
        {
            0xAA, 0x01, 0x03, 0x10,
            0xAA, 0x01, 0x03,
            0x10, 0x20, 0x30, 0x02
        };

        const uint32_t timestamps[] =
        {
            0, 5, 10, 15,
            200, 205, 210,
            215, 220, 225, 230
        };

        printf("\n========== TEST 2: TIMEOUT AND RECOVERY ==========\n");

        UART_Parser_Init(&parser, DEFAULT_TIMEOUT_MS);

        UART_Parser_FeedBuffer(
            &parser,
            data,
            timestamps,
            sizeof(data) / sizeof(data[0])
        );
    }


    /* Test 3: Two valid frames back-to-back */
    {
        const uint8_t data[] =
        {
            /* Frame 1 */
            0xAA, 0x01, 0x03,
            0x10, 0x20, 0x30, 0x02,

            /* Frame 2 */
            0xAA, 0x02, 0x02,
            0xA1, 0xB2, 0x13
        };

        const uint32_t timestamps[] =
        {
            0, 5, 10, 15, 20, 25, 30,
            35, 40, 45, 50, 55, 60
        };

        printf("\n========== TEST 3: BACK-TO-BACK FRAMES ==========\n");

        UART_Parser_Init(&parser, DEFAULT_TIMEOUT_MS);

        UART_Parser_FeedBuffer(
            &parser,
            data,
            timestamps,
            sizeof(data) / sizeof(data[0])
        );
    }


    /* Test 4: Timeout disabled */
    {
        const uint8_t data[] =
        {
            0xAA, 0x01, 0x03,
            0x10, 0x20, 0x30, 0x02
        };

        const uint32_t timestamps[] =
        {
            0, 5, 10, 15, 1000, 1005, 1010
        };

        printf("\n========== TEST 4: TIMEOUT DISABLED ==========\n");

        UART_Parser_Init(&parser, 0U);

        UART_Parser_FeedBuffer(
            &parser,
            data,
            timestamps,
            sizeof(data) / sizeof(data[0])
        );
    }

    return 0;
}
