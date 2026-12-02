# 1. ТЕОРЕТИЧНІ ВІДОМОСТІ







Мережевий сніфер (packet sniffer) — це програмний або апаратно-програмний інструмент, призначений для перехоплення, декодування та аналізу мережевого трафіку, що проходить через мережевий інтерфейс комп'ютера. Він використовується для діагностики мережевих з'єднань, пошуку несправностей, моніторингу активності та аналізу безпеки.







Для реалізації сніфера у середовищі Windows використовується інтерфейс програмування Windows Sockets 2 (**Winsock2**) та механізм **сирих сокетів (raw sockets)**. Звичайні сокети (`SOCK_STREAM`, `SOCK_DGRAM`) передають прикладній програмі лише корисне навантаження (payload), приховуючи заголовки транспортного та мережевого рівнів. Натомість сирий сокет (`socket(AF_INET, SOCK_RAW, IPPROTO_IP)`) надає доступ до сирих байтів пакетів разом із заголовками протоколів.







У звичайному режимі роботи мережевий адаптер пропускає до ОС лише ті кадри, чия MAC-адреса призначення збігається з адресою самого адаптера або є широкомовною/груповою. Для перехоплення всього трафіку інтерфейс переводять у режим нерозбірливого прийому (**promiscuous mode**). У Windows це виконується викликом `ioctlsocket(sock, SIO_RCVALL, &flag)` після прив'язки (`bind`) сокета до конкретного локального IPv4-інтерфейсу. Для виконання цієї операції обов'язково потрібні права адміністратора.







Оскільки мережеві протоколи передають багатобайтові цілі числа у порядку **big-endian** (network byte order, старший байт перший), а процесори архітектури x86/x64 у Windows використовують **little-endian** (host byte order), усі 16- та 32-бітні поля заголовків (порти, довжини, EtherType, порядкові номери) перед аналізом і виведенням необхідно конвертувати функціями `ntohs()` та `ntohl()`.







# 2. ФОРМАТИ ЗАГОЛОВКІВ ETHERNET, IPv4, TCP, UDP







## 2.1. Структура `eth_header` (Ethernet II Frame, 14 байт)







Кадр рівня каналу даних (Data Link Layer, L2) починається з 14-байтового заголовка Ethernet II:







| Поле структури | Розмір (байти) | Опис |



|---|---|---|



| `dst[6]` | 6 | MAC-адреса отримувача (Destination MAC) |



| `src[6]` | 6 | MAC-адреса відправника (Source MAC) |



| `type` | 2 | EtherType — ідентифікатор протоколу верхнього рівня |







Основні значення `EtherType`:



- `0x0800` — IPv4 (саме ці пакети аналізує розроблений сніфер);



- `0x0806` — ARP;



- `0x86DD` — IPv6.







```c



struct eth_header {



    unsigned char dst[6];



    unsigned char src[6];



    unsigned short type;



};



```







## 2.2. Структура `ip_header` (IPv4 Header, 20–60 байт)







Заголовок мережевого рівня (Network Layer, L3) має змінну довжину від 20 до 60 байт залежно від наявності опцій:







| Поле структури | Розмір (біти) | Опис |



|---|---|---|



| `ihl_version` | 8 | Старші 4 біти — версія (`4` для IPv4), молодші 4 біти — IHL (довжина заголовка у 32-бітних словах; `ihl * 4` у байтах) |



| `tos` | 8 | Type of Service (DSCP / ECN) |



| `total_length` | 16 | Повна довжина IP-пакета (заголовок + дані) у байтах |



| `id` | 16 | Ідентифікатор фрагментації |



| `flags_offset` | 16 | Прапорці фрагментації (3 біти) та зміщення фрагмента (13 біт) |



| `ttl` | 8 | Time To Live — максимальна кількість переходів (хопів) |



| `protocol` | 8 | Код протоколу верхнього рівня: `1` — ICMP, `6` — TCP, `17` — UDP |



| `checksum` | 16 | Контрольна сума заголовка IPv4 |



| `src` | 32 | IPv4-адреса джерела |



| `dst` | 32 | IPv4-адреса призначення |







```c



struct ip_header {



    unsigned char ihl_version;



    unsigned char tos;



    unsigned short total_length;



    unsigned short id;



    unsigned short flags_offset;



    unsigned char ttl;



    unsigned char protocol;



    unsigned short checksum;



    unsigned int src;



    unsigned int dst;



};



```







## 2.3. Структура `tcp_header` (TCP Header, від 20 байт)







Заголовок транспортного рівня (Transport Layer, L4) для протоколу TCP із встановленням з'єднання:







| Поле структури | Розмір (біти) | Опис |



|---|---|---|



| `src_port` | 16 | Порт відправника |



| `dst_port` | 16 | Порт отримувача |



| `seq` | 32 | Sequence Number — порядковий номер першого байта даних |



| `ack` | 32 | Acknowledgment Number — номер очікуваного байта підтвердження |



| `offset_flags` | 16 | Data Offset (4 біти, довжина заголовка в 32-бітних словах), Reserved (3 біти) та 9 біт прапорців (`FIN=0x001`, `SYN=0x002`, `RST=0x004`, `PSH=0x008`, `ACK=0x010`, `URG=0x020`) |



| `window` | 16 | Розмір вікна прийому (Window Size) |



| `checksum` | 16 | Контрольна сума TCP-сегмента |



| `urgent_ptr` | 16 | Вказівник термінових даних (Urgent Pointer) |







```c



struct tcp_header {



    unsigned short src_port;



    unsigned short dst_port;



    unsigned int seq;



    unsigned int ack;



    unsigned short offset_flags;



    unsigned short window;



    unsigned short checksum;



    unsigned short urgent_ptr;



};



```







## 2.4. Структура `udp_header` (UDP Header, 8 байт)







Заголовок транспортного рівня для протоколу UDP без встановлення з'єднання:







| Поле структури | Розмір (біти) | Опис |



|---|---|---|



| `src_port` | 16 | Порт відправника |



| `dst_port` | 16 | Порт отримувача |



| `length` | 16 | Загальна довжина UDP-дейтаграми (заголовок + дані) у байтах |



| `checksum` | 16 | Контрольна сума заголовка та даних |







```c



struct udp_header {



    unsigned short src_port;



    unsigned short dst_port;



    unsigned short length;



    unsigned short checksum;



};



```







Для точного побайтового накладання цих структур на буфер пам'яті без вирівнювання (padding) компілятора використовується директива `#pragma pack(push, 1)` ... `#pragma pack(pop)`.







# 3. ДЕТАЛЬНИЙ РОЗБІР КЛЮЧОВИХ ФУНКЦІЙ WINSOCK2 ТА WINAPI







## 3.1. Функція `WSAStartup`







### Синтаксис:







```c



#include <winsock2.h>



int WSAStartup(



    WORD      wVersionRequested,



    LPWSADATA lpWSAData



);



```







Файл, який включає прототип — `winsock2.h` (бібліотека `ws2_32.lib`).







### Описання:







Ініціалізує використання бібліотеки Winsock (`Ws2_32.dll`) поточним процесом. Має бути викликана до будь-якої іншої функції Winsock.







### Параметри:







- `wVersionRequested` (`WORD`) — найвища версія специфікації Windows Sockets, яку може використовувати застосунок. Старший байт задає мінорну версію, молодший — мажорну. Зазвичай формується макросом `MAKEWORD(2, 2)`.



- `lpWSAData` (`LPWSADATA`) — вказівник на структуру `WSADATA`, у яку система записує відомості про реалізацію Winsock.







### Повернені значення:







- При успіху повертає `0`.



- При помилці повертає код помилки (наприклад, `WSASYSNOTREADY`, `WSAVERNOTSUPPORTED`, `WSAEINPROGRESS`, `WSAEPROCLIM`, `WSAEFAULT`).







## 3.2. Функція `socket`







### Синтаксис:







```c



#include <winsock2.h>



SOCKET socket(



    int af,



    int type,



    int protocol



);



```







### Описання:







Створює сокет (кінцеву точку зв'язку) та повертає його дескриптор.







### Параметри та основні константи:







- `af` (`int`) — сімейство адрес (address family):



  - `AF_INET` — IPv4 (використовується в роботі);



  - `AF_INET6` — IPv6;



  - `AF_UNSPEC` — не визначено.



- `type` (`int`) — тип сокета:



  - `SOCK_RAW` — сирий сокет (доступ до заголовків мережевого рівня);



  - `SOCK_STREAM` — потоковий сокет (TCP);



  - `SOCK_DGRAM` — дейтаграмний сокет (UDP).



- `protocol` (`int`) — протокол:



  - `IPPROTO_IP` (0) — рівень IP (для перехоплення всіх IP-пакетів у Windows);



  - `IPPROTO_ICMP` (1) — ICMP;



  - `IPPROTO_TCP` (6) — TCP;



  - `IPPROTO_UDP` (17) — UDP.







### Повернені значення:







- При успіху повертає дійсний дескриптор сокета типу `SOCKET`.



- При помилці повертає `INVALID_SOCKET`. Код помилки отримується через `WSAGetLastError()` (зокрема `WSAEACCES` при відсутності прав адміністратора для `SOCK_RAW`).







## 3.3. Функція `bind`







### Синтаксис:







```c



#include <winsock2.h>



int bind(



    SOCKET                s,



    const struct sockaddr *name,



    int                   namelen



);



```







### Описання:







Прив'язує створений сокет до конкретної локальної IP-адреси мережевого інтерфейсу та номера порту. Для сирого сокета перед увімкненням `SIO_RCVALL` прив'язка до локального IPv4-інтерфейсу є обов'язковою.







### Параметри:







- `s` (`SOCKET`) — дескриптор незв'язаного сокета.



- `name` (`const struct sockaddr *`) — вказівник на структуру `sockaddr_in` (приведену до `struct sockaddr *`), де задано `sin_family = AF_INET` та локальну адресу `sin_addr`.



- `namelen` (`int`) — розмір структури `name` у байтах (`sizeof(addr)`).







### Повернені значення:







- `0` — при успіху.



- `SOCKET_ERROR` (-1) — при помилці (деталі через `WSAGetLastError()`).







## 3.4. Функція `ioctlsocket`







### Синтаксис:







```c



#include <winsock2.h>



int ioctlsocket(



    SOCKET s,



    long   cmd,



    u_long *argp



);



```







Файл прототипу — `winsock2.h` (константа `SIO_RCVALL` визначена в `mstcpip.h`, що підключається через `ws2tcpip.h` / `winsock2.h` у Windows SDK).







### Описання:







Керує режимами вводу-виводу сокета. У сніфері використовується для переведення мережевого інтерфейсу в promiscuous mode.







### Параметри та константи команд (`cmd`):







- `s` (`SOCKET`) — дескриптор сокета.



- `cmd` (`long`) — команда керування:



  - `SIO_RCVALL` (або `RCVALL_ON = 1`, `RCVALL_OFF = 0`) — вмикає/вимикає прийом усіх вхідних і вихідних IP-пакетів на інтерфейсі;



  - `SIO_RCVALL_MCAST` — прийом лише multicast-пакетів;



  - `SIO_RCVALL_IGMPMCAST` — прийом IGMP-пакетів;



  - `FIONBIO` — перемикання неблокуючого режиму (`*argp != 0`);



  - `FIONREAD` — визначення кількості байтів, доступних для читання.



- `argp` (`u_long *`) — вказівник на параметр команди (`DWORD flag = 1` для увімкнення, `0` для вимкнення).







### Повернені значення:







- `0` — успішне виконання.



- `SOCKET_ERROR` — помилка (без прав адміністратора повертає `WSAEACCES`).







## 3.5. Функції `recv` та `recvfrom`







### Синтаксис:







```c



#include <winsock2.h>



int recv(



    SOCKET s,



    char   *buf,



    int    len,



    int    flags



);







int recvfrom(



    SOCKET          s,



    char            *buf,



    int             len,



    int             flags,



    struct sockaddr *from,



    int             *fromlen



);



```







### Описання:







Функція `recv` зчитує дані з підключеного або прив'язаного сирого сокета у буфер `buf`. Функція `recvfrom` виконує те саме, але додатково повертає адресу відправника у структурі `from`.







### Параметри та прапорці:







- `s` (`SOCKET`) — дескриптор сокета.



- `buf` (`char *`) — буфер для прийнятих байтів (у програмі розміром `MAX_PACKET = 65536`).



- `len` (`int`) — розмір буфера в байтах.



- `flags` (`int`) — бітова комбінація прапорців (зазвичай `0`):



  - `MSG_PEEK` — читає дані без видалення їх із черги сокета;



  - `MSG_OOB` — обробка позасмугових (out-of-band) даних;



  - `MSG_WAITALL` — очікує заповнення всього запитаного обсягу `len`.







### Повернені значення:







- Додатне число — кількість фактично отриманих байтів.



- `0` — коректне закриття з'єднання (для потокових сокетів).



- `SOCKET_ERROR` (-1) — помилка прийому.







## 3.6. Функції перетворення порядку байтів `ntohs` та `ntohl`







### Синтаксис:







```c



#include <winsock2.h>



u_short ntohs(u_short netshort);



u_long  ntohl(u_long netlong);



```







### Описання:







Перетворюють 16-бітне (`ntohs` — network to host short) та 32-бітне (`ntohl` — network to host long) беззнакове ціле число з мережевого порядку байтів (big-endian) у порядок байтів хоста (little-endian на x86/x64).







### Параметри та повернені значення:







- Приймають значення в мережевому порядку байтів (`netshort`, `netlong`).



- Повертають відповідне значення у порядку байтів локальної машини.







## 3.7. Функції завершення роботи `closesocket` та `WSACleanup`







### Синтаксис:







```c



#include <winsock2.h>



int closesocket(SOCKET s);



int WSACleanup(void);



```







### Описання:







- `closesocket(s)` закриває відкритий дескриптор сокета `s` та звільняє пов'язані з ним системні ресурси. Повертає `0` при успіху або `SOCKET_ERROR` при помилці.



- `WSACleanup()` завершує роботу з бібліотекою `Ws2_32.dll` (зменшує лічильник ініціалізацій `WSAStartup`). Має викликатися один раз на кожен успішний виклик `WSAStartup`. Повертає `0` при успіху або `SOCKET_ERROR` при помилці.







# 4. АЛГОРИТМ І СТРУКТУРА ПРОГРАМИ







Алгоритм роботи консольного сніфера `sniffer.c`:



1. Розбір аргументів командного рядка: `--count N` (кількість пакетів для перехоплення; `0` означає нескінченний цикл) та `--filter tcp|udp|icmp` (фільтрація за протоколом).



2. Виведення попередження про необхідність прав адміністратора.



3. Ініціалізація Winsock2 викликом `WSAStartup(MAKEWORD(2, 2), &wsa)`.



4. Визначення локального імені хоста (`gethostname`) та отримання локальної IPv4-адреси (`gethostbyname`).



5. Створення сирого сокета `socket(AF_INET, SOCK_RAW, IPPROTO_IP)`.



6. Прив'язка сокета до локального інтерфейсу через `bind()`.



7. Увімкнення promiscuous mode через `ioctlsocket(sock, SIO_RCVALL, &flag)` зі значенням `flag = 1`.



8. Цикл перехоплення пакетів викликом `recv(sock, buffer, sizeof(buffer), 0)` і передача буфера у функцію `parse_packet()`:



   - перевірка мінімальної довжини (`ETH_HEADER_LEN = 14`);



   - читання `eth_header` та перевірка `ntohs(eth->type) == 0x0800` (IPv4);



   - читання `ip_header`, перевірка версії (`ver == 4`), обчислення довжини IP-заголовка `ip_hdr_len = ihl * 4`, фільтрація за `proto` (`1`, `6`, `17`) та параметром `--filter`;



   - вивід MAC-адрес (`print_mac`), IP-адрес (`inet_ntoa`), `TTL`, `IHL`, `LEN` і назви протоколу (`proto_name`);



   - залежно від `proto` — декодування `tcp_header` (порти, `DATAOFF`, прапорці `FIN/SYN/RST/PSH/ACK/URG`), `udp_header` (порти, довжина) або повідомлення для `ICMP`.



9. Коректне завершення: вимкнення `SIO_RCVALL` (`off = 0`), `closesocket(sock)`, `WSACleanup()`.







Додатково до складу проєкту входить утиліта `tools/parse_capture.ts` (на TypeScript/Node.js без сторонніх залежностей), яка читає текстовий лог сніфера, підраховує загальну кількість IP-пакетів, статистику за протоколами та топ-10 IP-адрес джерела й призначення.







# 5. ТЕКСТ ПРОГРАМИ







Нижче наведено точні тексти файлів з поточного каталогу проєкту.







## Файл `src/sniffer.c`







```c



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



```







## Файл `tools/parse_capture.ts`







```ts



// parse_capture.ts

// Node built-ins only. Parses a text capture/log and summarizes packet counts.

// Author: Цимбалюк Р. І.

import * as fs from "fs";



interface Stats {

  total: number;

  byProto: Record<string, number>;

  srcIp: Record<string, number>;

  dstIp: Record<string, number>;

}



function main(): void {

  const file = process.argv[2];

  if (!file) {

    console.error("Usage: npx ts-node tools/parse_capture.ts <capture.txt>");

    process.exit(1);

  }

  const text = fs.readFileSync(file, "utf8");

  const lines = text.split(/\r?\n/);

  const stats: Stats = { total: 0, byProto: {}, srcIp: {}, dstIp: {} };



  for (const line of lines) {

    const m = line.match(/\[IP\]\s*SRC[=:]\s*(\S+)\s+DST[=:]\s*(\S+)/);

    if (!m) continue;

    stats.total++;

    const protoMatch = line.match(/PROTO:\s*(\w+)/);

    const proto = protoMatch ? protoMatch[1] : "UNKNOWN";

    stats.byProto[proto] = (stats.byProto[proto] || 0) + 1;

    const src = m[1];

    const dst = m[2];

    stats.srcIp[src] = (stats.srcIp[src] || 0) + 1;

    stats.dstIp[dst] = (stats.dstIp[dst] || 0) + 1;

  }



  console.log("Total IP packets:", stats.total);

  console.log("By protocol:");

  for (const k of Object.keys(stats.byProto)) console.log("  ", k, stats.byProto[k]);

  console.log("Top source IPs:");

  Object.entries(stats.srcIp).sort((a, b) => b[1] - a[1]).slice(0, 10).forEach(([ip, n]) => console.log("  ", ip, n));

  console.log("Top destination IPs:");

  Object.entries(stats.dstIp).sort((a, b) => b[1] - a[1]).slice(0, 10).forEach(([ip, n]) => console.log("  ", ip, n));

}



main();

// END OF FILE



```







## Файл `build.bat`







```bat



@echo off

setlocal

cd /d "%~dp0"

if not defined MINGW_BIN set "MINGW_BIN=E:\msys64\ucrt64\bin"

set "PATH=%MINGW_BIN%;%PATH%"

where gcc.exe >nul 2>&1 || (echo GCC not found. Set MINGW_BIN.& exit /b 1)

gcc.exe -std=c11 -Wall -Wextra -O2 src\sniffer.c -o sniffer.exe -lws2_32 -liphlpapi

if errorlevel 1 exit /b 1

echo Build completed: sniffer.exe

endlocal

exit /b 0

REM End of file: build.bat



```







# 6. РЕЗУЛЬТАТИ РОБОТИ


sniffer.exe запущено без підвищених прав у режимі Npcap: --interface 4 --filter icmp --count 1. Для перевірки згенеровано один запит ping до локального шлюзу 192.168.8.1. Програма вибрала Wi-Fi інтерфейс, відкрила захоплення Ethernet і завершилася з кодом 0 після розбору одного IPv4/ICMP пакета. Зафіксований пакет: SRC=192.168.8.7, DST=192.168.8.1, PROTO=ICMP, TYPE=8, CODE=0. Повний вивід збережений у screenshots/packet-capture.txt.

![Фактичне захоплення одного ICMP-пакета через Npcap](screenshots/packet-capture-result.png)

Окремо перевірено --help; програма надрукувала довідку та завершилася кодом 2. Raw-IP режим не запускався.

# 7. ВИСНОВКИ

Розроблено мережевий аналізатор із Npcap-режимом та raw-IP режимом. На поточному ПК Npcap захопив один тестовий ICMP-пакет через Wi-Fi без підвищених прав. Raw-IP режим не запускався.

Посилання на GitHub: https://github.com/RuslanTsri/StMP











---
