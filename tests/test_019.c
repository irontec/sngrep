/**************************************************************************
 **
 ** sngrep - SIP Messages flow viewer
 **
 ** Copyright (C) 2013-2026 Ivan Alonso (Kaian)
 ** Copyright (C) 2013-2026 Irontec SL. All rights reserved.
 **
 ** This program is free software: you can redistribute it and/or modify
 ** it under the terms of the GNU General Public License as published by
 ** the Free Software Foundation, either version 3 of the License, or
 ** (at your option) any later version.
 **
 ** This program is distributed in the hope that it will be useful,
 ** but WITHOUT ANY WARRANTY; without even the implied warranty of
 ** MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 ** GNU General Public License for more details.
 **
 ** You should have received a copy of the GNU General Public License
 ** along with this program.  If not, see <http://www.gnu.org/licenses/>.
 **
 ****************************************************************************/
/**
 * @file test_019.c
 *
 * Unit tests for address_is_local, which the call flow uses to show
 * the addresses of this host in bold (cf.localhighlight).
 */
#include "config.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <pcap.h>
#include <arpa/inet.h>
#include "../src/address.h"

int
main(void)
{
    pcap_if_t *devices, *dev;
    pcap_addr_t *da;
    char errbuf[PCAP_ERRBUF_SIZE];
    address_t addr;
    int checked = 0;

    if (pcap_findalldevs(&devices, errbuf) != 0) {
        printf("pcap_findalldevs failed: %s\n", errbuf);
        return 0;
    }

    // Every address of every device must be reported as local
    for (dev = devices; dev; dev = dev->next) {
        for (da = dev->addresses; da; da = da->next) {
            if (!da->addr)
                continue;

            memset(&addr, 0, sizeof(addr));
            if (da->addr->sa_family == AF_INET) {
                inet_ntop(AF_INET, &((struct sockaddr_in *) da->addr)->sin_addr,
                          addr.ip, sizeof(addr.ip));
#ifdef USE_IPV6
            } else if (da->addr->sa_family == AF_INET6) {
                inet_ntop(AF_INET6, &((struct sockaddr_in6 *) da->addr)->sin6_addr,
                          addr.ip, sizeof(addr.ip));
#endif
            } else {
                continue;
            }

            if (!address_is_local(addr)) {
                printf("%s on %s is not reported as local\n", addr.ip, dev->name);
                assert(0);
            }
            checked++;
        }
    }
    pcap_freealldevs(devices);
    printf("%d local addresses checked\n", checked);

    // An address from the documentation ranges is not local
    strcpy(addr.ip, "192.0.2.1");
    assert(!address_is_local(addr));
#ifdef USE_IPV6
    strcpy(addr.ip, "2001:db8::1");
    assert(!address_is_local(addr));
#endif

    return 0;
}
