
#include <stdio.h>
#include <stdlib.h>
#include <pcap.h>
#include <arpa/inet.h>
#include <netinet/ip.h>
#include <netinet/tcp.h>
#include <net/ethernet.h>

void packet_handler(unsigned char *args,
                    const struct pcap_pkthdr *header,
                    const unsigned char *packet)
{
    struct ether_header *eth;
    struct ip *ip_header;
    struct tcphdr *tcp;

    int ethernet_len = sizeof(struct ether_header);

    if (header->caplen < ethernet_len)
        return;

    eth = (struct ether_header *)packet;

    if (ntohs(eth->ether_type) != ETHERTYPE_IP)
        return;

    ip_header = (struct ip *)(packet + ethernet_len);

    int ip_len = ip_header->ip_hl * 4;

    if (ip_header->ip_v != 4 ||
        ip_header->ip_p != IPPROTO_TCP ||
        ip_len < 20 ||
        header->caplen < ethernet_len + ip_len + 20)
        return;

    tcp = (struct tcphdr *)(packet + ethernet_len + ip_len);

    printf("\n========== TCP PACKET ANALYSIS ==========\n");

    printf("\nPacket Length     : %u bytes\n", header->len);

    printf("\n--- IP DETAILS ---\n");
    printf("Source IP         : %s\n",
           inet_ntoa(ip_header->ip_src));
    printf("Destination IP    : %s\n",
           inet_ntoa(ip_header->ip_dst));

    printf("\n--- TCP HEADER ---\n");
    printf("Source Port       : %u\n", ntohs(tcp->source));
    printf("Destination Port  : %u\n", ntohs(tcp->dest));
    printf("Sequence Number   : %u\n", ntohl(tcp->seq));
    printf("Acknowledgment No.: %u\n", ntohl(tcp->ack_seq));
    printf("Header Length     : %d bytes\n", tcp->doff * 4);
    printf("Window Size       : %u\n", ntohs(tcp->window));
    printf("Checksum          : 0x%04X\n", ntohs(tcp->check));

    printf("\n--- TCP FLAGS ---\n");
    printf("SYN : %d\n", tcp->syn);
    printf("ACK : %d\n", tcp->ack);
    printf("FIN : %d\n", tcp->fin);
    printf("RST : %d\n", tcp->rst);
    printf("PSH : %d\n", tcp->psh);
    printf("URG : %d\n", tcp->urg);

    printf("=========================================\n");
}

int main()
{
    pcap_t *handle;
    char error_buffer[PCAP_ERRBUF_SIZE];
    char *device;

    device = pcap_lookupdev(error_buffer);

    if (device == NULL) {
        printf("Device Error: %s\n", error_buffer);
        return 1;
    }

    printf("Network Interface: %s\n", device);
    printf("Capturing TCP Packets...\n");
    printf("Press Ctrl+C to stop.\n");

    handle = pcap_open_live(device, 65536, 1, 1000,
                            error_buffer);

    if (handle == NULL) {
        printf("Capture Error: %s\n", error_buffer);
        return 1;
    }

    if (pcap_datalink(handle) != DLT_EN10MB) {
        printf("Ethernet interface required.\n");
        pcap_close(handle);
        return 1;
    }

    struct bpf_program filter;

    if (pcap_compile(handle, &filter, "tcp", 0,
                     PCAP_NETMASK_UNKNOWN) == -1) {
        printf("Filter compilation failed: %s\n",
               pcap_geterr(handle));
        pcap_close(handle);
        return 1;
    }

    if (pcap_setfilter(handle, &filter) == -1) {
        printf("Setting filter failed: %s\n",
               pcap_geterr(handle));
        pcap_freecode(&filter);
        pcap_close(handle);
        return 1;
    }

    pcap_freecode(&filter);

    pcap_loop(handle, 0, packet_handler, NULL);

    pcap_close(handle);
    return 0;
}
