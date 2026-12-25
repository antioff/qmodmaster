/*
 * %check of qmodmaster: the bus monitor (src/busmonitortap.c) must see the
 * raw frames that the system libmodbus sends and receives, TCP and RTU.
 * If libmodbus changes the way it does input/output, this test fails.
 */
#define _GNU_SOURCE
#include <errno.h>
#include <pty.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <signal.h>
#include <unistd.h>
#include <modbus.h>
#include "busmonitortap.h"

static uint8_t tx[512], rx[512];
static int txn, rxn, txc, rxc;
void busMonitorRawRequestData(uint8_t *d, int n) { memcpy(tx, d, n); txn = n; txc++; }
void busMonitorRawResponseData(uint8_t *d, int n) { memcpy(rx, d, n); rxn = n; rxc++; }

#define CHECK(c) do { if (!(c)) { printf("FAILED line %d: %s\n", __LINE__, #c); exit(1); } } while (0)

static void dump(const char *t, uint8_t *d, int n)
{
    printf("%s", t);
    for (int i = 0; i < n; i++) printf(" %02x", d[i]);
    printf("\n");
}

static void reset(void) { txn = rxn = txc = rxc = 0; }

static int rd(modbus_t *c, int addr, int n, uint16_t *v)
{
    reset();
    busMonitorTapStart(modbus_get_socket(c));
    int r = modbus_read_registers(c, addr, n, v);
    int e = errno;
    busMonitorTapStop();
    CHECK(errno == e);
    dump(" Tx", tx, txn); dump(" Rx", rx, rxn);
    return r;
}

static uint16_t crc(const uint8_t *d, int n)
{
    uint16_t c = 0xffff;
    while (n--) { c ^= *d++; for (int i = 0; i < 8; i++) c = c & 1 ? (c >> 1) ^ 0xa001 : c >> 1; }
    return c;
}

int main(void)
{
    uint16_t v[125];
    /* TCP: the slave is libmodbus itself in a child process */
    modbus_t *s = modbus_new_tcp("127.0.0.1", 15502);
    int ls = modbus_tcp_listen(s, 1);
    CHECK(ls >= 0);
    pid_t p = fork();
    if (!p) {
        modbus_mapping_t *m = modbus_mapping_new(0, 0, 200, 0);
        for (int i = 0; i < 200; i++) m->tab_registers[i] = 0x1100 + i;
        modbus_tcp_accept(s, &ls);
        uint8_t q[MODBUS_TCP_MAX_ADU_LENGTH]; int n;
        while ((n = modbus_receive(s, q)) >= 0) if (n) modbus_reply(s, q, n, m);
        _exit(0);
    }
    modbus_t *c = modbus_new_tcp("127.0.0.1", 15502);
    CHECK(modbus_enable_quirks(c, MODBUS_QUIRK_MAX_SLAVE) == 0);
    CHECK(modbus_set_slave(c, 250) == 0);
    CHECK(modbus_connect(c) == 0);
    printf("TCP read\n");
    CHECK(rd(c, 3, 2, v) == 2 && v[0] == 0x1103);
    CHECK(txc == 1 && txn == 12 && tx[6] == 250 && tx[7] == 3);
    CHECK(rxc == 1 && rxn == 13 && !memcmp(rx + 9, "\x11\x03\x11\x04", 4));
    CHECK(rd(c, 0, 125, v) == 125 && rxc == 1 && rxn == 259);
    printf("TCP exception\n");
    CHECK(rd(c, 500, 1, v) == -1 && rxn == 9 && rx[7] == 0x83);
    printf("TCP write\n");
    reset(); busMonitorTapStart(modbus_get_socket(c));
    CHECK(modbus_write_register(c, 1, 0xabcd) == 1); busMonitorTapStop();
    CHECK(txn == 12 && rxn == 12 && !memcmp(tx, rx, 12));
    reset();   /* no tap: nothing is reported */
    CHECK(modbus_read_registers(c, 0, 1, v) == 1 && !txc && !rxc);
    modbus_close(c); modbus_free(c); waitpid(p, NULL, 0);

    /* RTU: the slave answers on the other side of a pseudo-terminal */
    int mfd, sfd; char name[256];
    if (openpty(&mfd, &sfd, name, NULL, NULL)) {
        /* hasher without --mountpoints=/dev/pts */
        printf("RTU: SKIPPED, no pseudo-terminals here\nbus monitor: OK (TCP only)\n");
        return 0;
    }
    c = modbus_new_rtu(name, 9600, 'N', 8, 1);
    modbus_set_slave(c, 1);
    CHECK(modbus_connect(c) == 0);
    p = fork();
    if (!p) {
        uint8_t q[8]; int n = 0;
        while (n < 8) n += read(mfd, q + n, 8 - n);
        uint8_t a[7] = { 1, 3, 2, 0x12, 0x34 };
        uint16_t k = crc(a, 5); a[5] = k & 255; a[6] = k >> 8;
        if (write(mfd, a, 3) != 3) _exit(1);   /* in two parts, as on a line */
        usleep(20000);
        if (write(mfd, a + 3, 4) != 4) _exit(1);
        sleep(3); _exit(0);
    }
    printf("RTU read\n");
    CHECK(rd(c, 0, 1, v) == 1 && v[0] == 0x1234);
    CHECK(txn == 8 && crc(tx, 8) == 0 && rxc == 1 && rxn == 7 && crc(rx, 7) == 0);
    printf("RTU timeout\n");
    CHECK(rd(c, 0, 1, v) == -1 && errno == ETIMEDOUT && txc == 1 && rxc == 0);
    kill(p, 9);
    printf("bus monitor: OK\n");
    return 0;
}
