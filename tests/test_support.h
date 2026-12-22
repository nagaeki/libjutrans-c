#ifndef JUTRANS_TEST_SUPPORT_H
#define JUTRANS_TEST_SUPPORT_H

#include <stdio.h>

#define CHECK(condition)                                                     \
    do {                                                                     \
        if (!(condition)) {                                                  \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__,         \
                    __LINE__, #condition);                                   \
            return 0;                                                        \
        }                                                                    \
    } while (0)

#define TEST_MINIMAL_CONFIGURATION                                           \
    "{"                                                                      \
    "\"firewall\":{\"family\":{\"inet\":{\"filter\":[{"                      \
    "\"name\":\"edge-in\",\"term\":[{"                                       \
    "\"name\":\"allow-all\",\"then\":{\"accept\":true}"                       \
    "}]}]}}},\"interfaces\":{\"interface\":[{\"name\":\"eth0\","              \
    "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{"                        \
    "\"filter\":{\"input\":\"edge-in\"}}}}]}]}}"

#define TEST_MINIMAL_REQUEST                                                 \
    "{\"format_version\":1,\"target\":\"iptables\",\"configuration\":"        \
    TEST_MINIMAL_CONFIGURATION                                                \
    "}"

#define TEST_MATCHED_REQUEST                                                 \
    "{\"format_version\":1,\"target\":\"iptables\",\"configuration\":{"       \
    "\"firewall\":{\"family\":{\"inet\":{\"filter\":[{"                      \
    "\"name\":\"edge-in\",\"term\":[{"                                       \
    "\"name\":\"allow-https\",\"from\":{"                                    \
    "\"destination-port\":443,\"protocol\":\"tcp\","                         \
    "\"source-address\":\"192.0.2.129/24\","                                 \
    "\"destination-address\":\"198.51.100.10\","                             \
    "\"source-port\":1024},\"then\":{\"accept\":true}"                        \
    "}]}]}}},\"interfaces\":{\"interface\":[{\"name\":\"eth0\","              \
    "\"unit\":[{\"name\":\"0\",\"family\":{\"inet\":{"                        \
    "\"filter\":{\"input\":\"edge-in\"}}}}]}]}}}"

#define TEST_EXPECTED_RESTORE_INPUT                                          \
    "*filter\n"                                                              \
    ":JUTRANS-edge-in - [0:0]\n"                                             \
    "-A JUTRANS-edge-in -j ACCEPT\n"                                         \
    "-A JUTRANS-edge-in -j DROP\n"                                           \
    "-I INPUT 1 -i eth0 -j JUTRANS-edge-in\n"                                \
    "-I FORWARD 1 -i eth0 -j JUTRANS-edge-in\n"                              \
    "COMMIT\n"

#define TEST_EXPECTED_MATCHED_RESTORE_INPUT                                  \
    "*filter\n"                                                              \
    ":JUTRANS-edge-in - [0:0]\n"                                             \
    "-A JUTRANS-edge-in -s 192.0.2.0/24 -d 198.51.100.10/32 -p tcp "         \
    "--sport 1024 --dport 443 -j ACCEPT\n"                                   \
    "-A JUTRANS-edge-in -j DROP\n"                                           \
    "-I INPUT 1 -i eth0 -j JUTRANS-edge-in\n"                                \
    "-I FORWARD 1 -i eth0 -j JUTRANS-edge-in\n"                              \
    "COMMIT\n"

#endif
