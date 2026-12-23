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
 * Unit test for the telephone events (DTMF) stored in the streams of a call.
 *
 * Streams and events are created with the real rtp.c functions and destroyed
 * with their call. Run it under valgrind to check that no memory is lost.
 */
#include "config.h"
#ifdef WITH_PCRE2
#define PCRE2_CODE_UNIT_WIDTH 8
#endif
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "../src/filter.h"
#include "../src/setting.h"
#include "../src/sip.h"

//! Calls checked by rtp.c to find the stream of a packet
static vector_t *active_calls;

/****************************************************************************
 * Stubs for dependencies outside of the tested code
 ****************************************************************************/
const char *
msg_get_attribute(struct sip_msg *msg, int id, char *value)
{
    return NULL;
}

const char *
msg_get_payload(sip_msg_t *msg)
{
    return "";
}

struct timeval
msg_get_time(sip_msg_t *msg)
{
    struct timeval t = { 0 };
    return t;
}

sip_call_t *
msg_get_call(const sip_msg_t *msg)
{
    return msg->call;
}

void
msg_destroyer(void *msg)
{
    vector_destroy(((sip_msg_t *) msg)->medias);
    free(msg);
}

int
setting_enabled(int id)
{
    return 0;
}

const char *
sip_transport_str(int transport)
{
    return "UDP";
}

vector_iter_t
sip_active_calls_iterator()
{
    return vector_iterator(active_calls);
}

const char *
filter_get(int type)
{
    return NULL;
}

void
filter_call_state_changed(sip_call_t *call)
{
}

/****************************************************************************
 * Helpers
 ****************************************************************************/

/**
 * @brief Check a RTP packet with a 4 bytes payload
 */
static rtp_stream_t *
check_rtp(address_t src, address_t dst, uint8_t format, uint8_t event, uint8_t flags)
{
    struct pcap_pkthdr header = { .caplen = 16, .len = 16 };
    u_char payload[16] = { 0x80, format };
    packet_t *packet = packet_create(4, IPPROTO_UDP, src, dst, 1);
    rtp_stream_t *stream;

    payload[12] = event;
    payload[13] = flags;
    payload[15] = 160;
    packet_add_frame(packet, &header, payload);
    packet_set_payload(packet, payload, sizeof(payload));
    stream = rtp_check_packet(packet);
    packet_destroy(packet);
    return stream;
}

int
main()
{
    address_t src = { "10.0.0.1", 10000 };
    address_t dst = { "10.0.0.2", 20000 };
    sip_call_t *call;
    sip_msg_t *msg;
    sdp_media_t *media;
    rtp_stream_t *audio, *dtmf;
    rtp_event_t *event;

    call = call_create("call-dtmf", "");
    active_calls = vector_create(1, 1);
    vector_append(active_calls, call);

    // Message with an audio media that supports telephone events
    msg = calloc(1, sizeof(sip_msg_t));
    assert(msg);
    msg->medias = vector_create(1, 1);
    vector_set_destroyer(msg->medias, media_destroyer);
    media = media_create(msg);
    media_add_format(media, 101, "telephone-event/8000");
    vector_append(msg->medias, media);
    call_add_message(call, msg);
    call_add_stream(call, stream_create(media, dst, PACKET_RTP));

    // Audio streams have no events
    audio = check_rtp(src, dst, 0, 0, 0);
    assert(audio);
    assert(vector_count(audio->events) == 0);

    // Telephone events are stored in their own stream
    dtmf = check_rtp(src, dst, 101, 5, 0x0a);
    assert(dtmf && dtmf != audio);
    assert(check_rtp(src, dst, 101, 5, 0x8a) == dtmf);
    assert(vector_count(dtmf->events) == 2);
    event = vector_first(dtmf->events);
    assert(event->dtmf == '5' && !event->end);
    event = vector_last(dtmf->events);
    assert(event->dtmf == '5' && event->end);

    // Destroying the call also destroys its streams and their events
    vector_destroy(active_calls);
    call_destroy(call);

    return 0;
}
