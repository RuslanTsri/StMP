/* File: sniffer.c
 * Captures Ethernet frames through Npcap and offers a Winsock raw-IP fallback.
 * Author: Цимбалюк Р. І.
 */
#define WIN32_LEAN_AND_MEAN
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma pack(push, 1)
typedef struct eth_header { uint8_t dst[6], src[6]; uint16_t type; } eth_header;
typedef struct ip_header {
    uint8_t ihl_version, tos;
    uint16_t total_length, id, flags_offset;
    uint8_t ttl, protocol;
    uint16_t checksum;
    uint32_t src, dst;
} ip_header;
typedef struct tcp_header {
    uint16_t src_port, dst_port;
    uint32_t seq, ack;
    uint8_t data_offset, flags;
    uint16_t window, checksum, urgent_ptr;
} tcp_header;
typedef struct udp_header { uint16_t src_port, dst_port, length, checksum; } udp_header;
#pragma pack(pop)

#define MAX_PACKET 65536
#define ETH_HEADER_LEN 14
#define PCAP_ERRBUF_SIZE 256

typedef struct pcap pcap_t;
typedef struct pcap_addr pcap_addr_t;
typedef struct pcap_if pcap_if_t;
typedef struct pcap_pkthdr { struct timeval ts; uint32_t caplen, len; } pcap_pkthdr;
struct pcap_addr { pcap_addr_t *next; struct sockaddr *addr, *netmask, *broadaddr, *dstaddr; };
struct pcap_if { pcap_if_t *next; char *name, *description; pcap_addr_t *addresses; unsigned int flags; };

typedef int (__cdecl *pcap_findalldevs_fn)(pcap_if_t **, char *);
typedef void (__cdecl *pcap_freealldevs_fn)(pcap_if_t *);
typedef pcap_t *(__cdecl *pcap_open_live_fn)(const char *, int, int, int, char *);
typedef int (__cdecl *pcap_datalink_fn)(pcap_t *);
typedef int (__cdecl *pcap_next_ex_fn)(pcap_t *, pcap_pkthdr **, const unsigned char **);
typedef const char *(__cdecl *pcap_geterr_fn)(pcap_t *);
typedef void (__cdecl *pcap_close_fn)(pcap_t *);

static void print_mac(const uint8_t *mac) {
    int i;
    for (i = 0; i < 6; ++i) printf(i ? ":%02X" : "%02X", mac[i]);
}

static const char *proto_name(uint8_t proto) {
    if (proto == IPPROTO_ICMP) return "ICMP";
    if (proto == IPPROTO_TCP) return "TCP";
    if (proto == IPPROTO_UDP) return "UDP";
    return "OTHER";
}

static int filter_matches(const char *filter, uint8_t proto) {
    if (!filter || strcmp(filter, "all") == 0) return 1;
    if (_stricmp(filter, "tcp") == 0) return proto == IPPROTO_TCP;
    if (_stricmp(filter, "udp") == 0) return proto == IPPROTO_UDP;
    if (_stricmp(filter, "icmp") == 0) return proto == IPPROTO_ICMP;
    return 0;
}

/* Parses one IPv4 packet; ip_offset is 14 for an Ethernet frame and 0 for raw IP. */
static int parse_ipv4(const unsigned char *buffer, size_t size, size_t ip_offset,
                      const eth_header *eth, const char *filter) {
    const ip_header *ip;
    size_t ip_size, ip_header_size, payload_size;
    uint8_t version, ihl;
    uint16_t total_length, fragment;
    char src[INET_ADDRSTRLEN], dst[INET_ADDRSTRLEN];
    struct in_addr src_addr, dst_addr;

    if (size < ip_offset + sizeof(ip_header)) return 0;
    ip = (const ip_header *)(buffer + ip_offset);
    version = (uint8_t)(ip->ihl_version >> 4);
    ihl = (uint8_t)(ip->ihl_version & 0x0F);
    ip_header_size = (size_t)ihl * 4;
    if (version != 4 || ihl < 5 || ip_header_size > size - ip_offset) return 0;
    total_length = ntohs(ip->total_length);
    if (total_length < ip_header_size || total_length > size - ip_offset) return 0;
    if (!filter_matches(filter, ip->protocol)) return 0;

    src_addr.s_addr = ip->src;
    dst_addr.s_addr = ip->dst;
    if (!InetNtopA(AF_INET, &src_addr, src, sizeof(src)) ||
        !InetNtopA(AF_INET, &dst_addr, dst, sizeof(dst))) return 0;
    if (eth) {
        printf("[ETH] SRC="); print_mac(eth->src);
        printf(" DST="); print_mac(eth->dst);
        printf(" TYPE=0x%04X\n", ntohs(eth->type));
    }
    printf("[IP] SRC=%s DST=%s TTL=%u IHL=%u LEN=%u PROTO=%s\n",
        src, dst, ip->ttl, ihl, total_length, proto_name(ip->protocol));

    fragment = ntohs(ip->flags_offset);
    if ((fragment & 0x1FFFu) != 0) {
        printf("[IP] Non-initial fragment; transport header omitted.\n");
        puts("---------------------------------------------------------");
        return 1;
    }
    payload_size = (size_t)total_length - ip_header_size;
    if (ip->protocol == IPPROTO_TCP) {
        const tcp_header *tcp;
        size_t tcp_size;
        uint16_t flags;
        if (payload_size < sizeof(tcp_header)) return 0;
        tcp = (const tcp_header *)(buffer + ip_offset + ip_header_size);
        tcp_size = (size_t)(tcp->data_offset >> 4) * 4;
        if ((tcp->data_offset >> 4) < 5 || tcp_size > payload_size) return 0;
        flags = (uint16_t)tcp->flags | ((uint16_t)(tcp->data_offset & 0x0F) << 8);
        printf("[TCP] %u -> %u DATAOFF=%u FLAGS:", ntohs(tcp->src_port), ntohs(tcp->dst_port), tcp->data_offset >> 4);
        if (flags & 0x001) printf(" FIN");
        if (flags & 0x002) printf(" SYN");
        if (flags & 0x004) printf(" RST");
        if (flags & 0x008) printf(" PSH");
        if (flags & 0x010) printf(" ACK");
        if (flags & 0x020) printf(" URG");
        if (flags & 0x040) printf(" ECE");
        if (flags & 0x080) printf(" CWR");
        if (flags & 0x100) printf(" NS");
        printf(" SEQ=%lu\n", (unsigned long)ntohl(tcp->seq));
    } else if (ip->protocol == IPPROTO_UDP) {
        const udp_header *udp;
        uint16_t udp_len;
        if (payload_size < sizeof(udp_header)) return 0;
        udp = (const udp_header *)(buffer + ip_offset + ip_header_size);
        udp_len = ntohs(udp->length);
        if (udp_len < sizeof(udp_header) || udp_len > payload_size) return 0;
        printf("[UDP] %u -> %u LEN=%u\n", ntohs(udp->src_port), ntohs(udp->dst_port), udp_len);
    } else if (ip->protocol == IPPROTO_ICMP) {
        if (payload_size < 2) return 0;
        printf("[ICMP] TYPE=%u CODE=%u\n", buffer[ip_offset + ip_header_size], buffer[ip_offset + ip_header_size + 1]);
    }
    puts("---------------------------------------------------------");
    return 1;
}

static int run_npcap(int interface_index, int count, const char *filter) {
    HMODULE library = LoadLibraryA("wpcap.dll");
    pcap_findalldevs_fn find_devices;
    pcap_freealldevs_fn free_devices;
    pcap_open_live_fn open_live;
    pcap_datalink_fn datalink;
    pcap_next_ex_fn next_packet;
    pcap_geterr_fn get_error;
    pcap_close_fn close_capture;
    pcap_if_t *devices = NULL, *device;
    pcap_t *capture;
    char error_buffer[PCAP_ERRBUF_SIZE] = {0};
    int i = 1, captured = 0, result;

    if (!library) {
        fprintf(stderr, "Npcap was not found. Install Npcap with WinPcap API compatibility enabled.\n");
        return 1;
    }
#define LOAD_PCAP(var, type, name) var = (type)GetProcAddress(library, name); if (!var) { fprintf(stderr, "Npcap is missing %s.\n", name); FreeLibrary(library); return 1; }
    LOAD_PCAP(find_devices, pcap_findalldevs_fn, "pcap_findalldevs")
    LOAD_PCAP(free_devices, pcap_freealldevs_fn, "pcap_freealldevs")
    LOAD_PCAP(open_live, pcap_open_live_fn, "pcap_open_live")
    LOAD_PCAP(datalink, pcap_datalink_fn, "pcap_datalink")
    LOAD_PCAP(next_packet, pcap_next_ex_fn, "pcap_next_ex")
    LOAD_PCAP(get_error, pcap_geterr_fn, "pcap_geterr")
    LOAD_PCAP(close_capture, pcap_close_fn, "pcap_close")
#undef LOAD_PCAP

    if (find_devices(&devices, error_buffer) == -1) {
        fprintf(stderr, "pcap_findalldevs: %s\n", error_buffer);
        FreeLibrary(library); return 1;
    }
    for (device = devices; device; device = device->next, ++i)
        printf("[%d] %s — %s\n", i, device->name, device->description ? device->description : "(no description)");
    if (!devices) { fprintf(stderr, "Npcap found no capture interfaces.\n"); FreeLibrary(library); return 1; }
    if (interface_index < 1) interface_index = 1;
    device = devices;
    for (i = 1; device && i < interface_index; ++i) device = device->next;
    if (!device) { fprintf(stderr, "Invalid interface index: %d\n", interface_index); free_devices(devices); FreeLibrary(library); return 1; }

    capture = open_live(device->name, MAX_PACKET, 1, 1000, error_buffer);
    if (!capture) {
        fprintf(stderr, "pcap_open_live: %s\n", error_buffer);
        free_devices(devices); FreeLibrary(library); return 1;
    }
    if (datalink(capture) != 1) {
        fprintf(stderr, "Selected interface does not provide Ethernet II frames (DLT_EN10MB).\n");
        close_capture(capture); free_devices(devices); FreeLibrary(library); return 1;
    }
    printf("Capturing Ethernet frames on %s (promiscuous mode, filter=%s, count=%d).\n",
        device->name, filter ? filter : "all", count);
    while (count <= 0 || captured < count) {
        pcap_pkthdr *header = NULL;
        const unsigned char *packet = NULL;
        result = next_packet(capture, &header, &packet);
        if (result == 0) continue;
        if (result == -2) break;
        if (result == -1) { fprintf(stderr, "Npcap capture error: %s\n", get_error(capture)); break; }
        if (header && packet && header->caplen >= ETH_HEADER_LEN) {
            const eth_header *eth = (const eth_header *)packet;
            if (ntohs(eth->type) == 0x0800 && parse_ipv4(packet, header->caplen, ETH_HEADER_LEN, eth, filter)) ++captured;
        }
    }
    close_capture(capture); free_devices(devices); FreeLibrary(library);
    printf("Done. Parsed %d IPv4 packets.\n", captured);
    return 0;
}

static int run_raw_ip(const char *bind_ip, int count, const char *filter) {
    SOCKET sock;
    struct sockaddr_in address;
    struct addrinfo hints, *addresses = NULL;
    char host[256], buffer[MAX_PACKET];
    DWORD flag = 1;
    int captured = 0;
    if (!bind_ip) {
        if (gethostname(host, sizeof(host)) == SOCKET_ERROR) { fprintf(stderr, "gethostname failed.\n"); return 1; }
        memset(&hints, 0, sizeof(hints)); hints.ai_family = AF_INET;
        if (getaddrinfo(host, NULL, &hints, &addresses) != 0 || !addresses) { fprintf(stderr, "Could not find local IPv4 address; pass --bind <IPv4>.\n"); return 1; }
        bind_ip = inet_ntoa(((struct sockaddr_in *)addresses->ai_addr)->sin_addr);
    }
    memset(&address, 0, sizeof(address)); address.sin_family = AF_INET;
    if (InetPtonA(AF_INET, bind_ip, &address.sin_addr) != 1) { fprintf(stderr, "Invalid bind IPv4 address.\n"); if (addresses) freeaddrinfo(addresses); return 1; }
    sock = socket(AF_INET, SOCK_RAW, IPPROTO_IP);
    if (sock == INVALID_SOCKET) { fprintf(stderr, "socket failed: %d (administrator rights may be required).\n", WSAGetLastError()); if (addresses) freeaddrinfo(addresses); return 1; }
    if (bind(sock, (struct sockaddr *)&address, sizeof(address)) == SOCKET_ERROR) { fprintf(stderr, "bind failed: %d\n", WSAGetLastError()); closesocket(sock); if (addresses) freeaddrinfo(addresses); return 1; }
    if (ioctlsocket(sock, SIO_RCVALL, &flag) == SOCKET_ERROR) { fprintf(stderr, "SIO_RCVALL failed: %d\n", WSAGetLastError()); closesocket(sock); if (addresses) freeaddrinfo(addresses); return 1; }
    printf("Capturing IP packets on %s. This mode does not include Ethernet headers.\n", bind_ip);
    while (count <= 0 || captured < count) {
        const int bytes = recv(sock, buffer, sizeof(buffer), 0);
        if (bytes == SOCKET_ERROR) { fprintf(stderr, "recv failed: %d\n", WSAGetLastError()); break; }
        if (parse_ipv4((const unsigned char *)buffer, (size_t)bytes, 0, NULL, filter)) ++captured;
    }
    flag = 0; ioctlsocket(sock, SIO_RCVALL, &flag);
    closesocket(sock); if (addresses) freeaddrinfo(addresses);
    printf("Done. Parsed %d raw IP packets.\n", captured);
    return 0;
}

int main(int argc, char **argv) {
    int count = 0, interface_index = 1, raw_mode = 0, i, result;
    const char *filter = NULL, *bind_ip = NULL, *log_path = NULL;
    WSADATA wsa;
    for (i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "--count") == 0 && i + 1 < argc) count = atoi(argv[++i]);
        else if (strcmp(argv[i], "--interface") == 0 && i + 1 < argc) interface_index = atoi(argv[++i]);
        else if (strcmp(argv[i], "--filter") == 0 && i + 1 < argc) filter = argv[++i];
        else if (strcmp(argv[i], "--raw-ip") == 0) raw_mode = 1;
        else if (strcmp(argv[i], "--bind") == 0 && i + 1 < argc) bind_ip = argv[++i];
        else if (strcmp(argv[i], "--log") == 0 && i + 1 < argc) log_path = argv[++i];
        else { fprintf(stderr, "Usage: sniffer.exe [--interface N] [--count N] [--filter tcp|udp|icmp] [--log FILE] [--raw-ip [--bind IPv4]]\n"); return 2; }
    }
    if (filter && _stricmp(filter, "tcp") != 0 && _stricmp(filter, "udp") != 0 && _stricmp(filter, "icmp") != 0 && _stricmp(filter, "all") != 0) {
        fprintf(stderr, "Invalid filter. Use tcp, udp, icmp, or all.\n"); return 2;
    }
    if (log_path && !freopen(log_path, "a", stdout)) { fprintf(stderr, "Could not open log file.\n"); return 1; }
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) { fprintf(stderr, "WSAStartup failed.\n"); return 1; }
    printf("=== Network sniffer (Lab 6) ===\n");
    result = raw_mode ? run_raw_ip(bind_ip, count, filter) : run_npcap(interface_index, count, filter);
    WSACleanup();
    return result;
}
/* End of file: sniffer.c */
