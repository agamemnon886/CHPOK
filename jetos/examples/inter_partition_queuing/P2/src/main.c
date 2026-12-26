/* Modified by Kirill Brazhnikov, 2026-10-31: built-in integer types (int,
 * unsigned, short, long, ...) are replaced with the fixed-width types
 * from <stdint.h>.
 *
 * Modified by Kirill Brazhnikov, 2026-11-07: the port name is passed as a
 * QUEUING_PORT_NAME_TYPE (the APEX services read all MAX_NAME_LENGTH
 * characters).
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: the entry points of processes are
 * converted to SYSTEM_ADDRESS_TYPE with a cast.
 */
#include <stdio.h>
#include <string.h>
//#include <arinc653/buffer.h>
#include <arinc653/partition.h>
#include <arinc653/time.h>
#include <arinc653/queueing.h>
#include <arinc653/sampling.h>

SAMPLING_PORT_ID_TYPE QP2;
#define SECOND 1000000000LL

static void first_process(void)
{
    RETURN_CODE_TYPE ret;

    struct {
        uint32_t x;
        char message[32];
        uint32_t y;
    } __attribute__((packed)) msg;

    msg.x = 0;
    strcpy(msg.message, "test qp message");
    msg.y = -1;

    while (1) {
        printf("PR2: sending queueing messages ...\n");
        for (int32_t i = 0; i < 10; i++) {
            SEND_QUEUING_MESSAGE(QP2, (MESSAGE_ADDR_TYPE) &msg, sizeof(msg), 0, &ret);
            //SEND_QUEUING_MESSAGE(QP2, (MESSAGE_ADDR_TYPE) &msg, sizeof(msg), INFINITE_TIME_VALUE, &ret);
            if (ret != NO_ERROR) {
                printf("error: %d\n", (int) ret);
            }

            msg.x++;
            msg.y--;
        }
        TIMED_WAIT(SECOND, &ret);
    }

}

static int32_t real_main(void)
{
    RETURN_CODE_TYPE ret;
    PROCESS_ID_TYPE pid;
    PROCESS_ATTRIBUTE_TYPE process_attrs = {
        .PERIOD = INFINITE_TIME_VALUE,
        .TIME_CAPACITY = INFINITE_TIME_VALUE,
        .STACK_SIZE = 8096, // the only accepted stack size!
        .BASE_PRIORITY = MIN_PRIORITY_VALUE,
        .DEADLINE = SOFT,
    };

    // create process 1
    process_attrs.ENTRY_POINT = (SYSTEM_ADDRESS_TYPE) first_process;
    strncpy(process_attrs.NAME, "process 1", sizeof(PROCESS_NAME_TYPE));

    CREATE_PROCESS(&process_attrs, &pid, &ret);
    if (ret != NO_ERROR) {
        printf("couldn't create process 1: %d\n", (int) ret);
        return 1;
    }
    
    START(pid, &ret);
    if (ret != NO_ERROR) {
        printf("couldn't start process 1: %d\n", (int) ret);
        return 1;
    } else {
        printf("process 1 \"started\" (it won't actually run until operating mode becomes NORMAL)\n");
    }


    // create ports
    static const QUEUING_PORT_NAME_TYPE qp2_name = "QP2";
    CREATE_QUEUING_PORT(qp2_name, 64, 10, SOURCE, FIFO, &QP2, &ret);


    // transition to NORMAL operating mode
    // N.B. if everything is OK, this never returns
    printf("going to NORMAL mode...\n");
    SET_PARTITION_MODE(NORMAL, &ret);

    if (ret != NO_ERROR) {
        printf("couldn't transit to normal operating mode: %d\n", (int) ret);
    }

    STOP_SELF();
    return 0;
}

void main(void) {
    real_main();
    STOP_SELF();
}
