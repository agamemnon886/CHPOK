/*
 * Institute for System Programming of the Russian Academy of Sciences
 * Copyright (C) 2016 ISPRAS
 * Copyright (C) 2026 Kirill Brazhnikov <agamemnon886@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation, Version 3.
 *
 * This program is distributed in the hope # that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.
 *
 * See the GNU General Public License version 3 for more details.
 *
 * Modified by Kirill Brazhnikov, 2026-11-08: Doxygen headers for the file
 * and its functions (the format of the function documentation, see
 * README.md).
 *
 * Modified by Kirill Brazhnikov, 2026-11-14: the port operations have the type
 * port_ops_t of lib/common.h; the duplicate declarations of the init and
 * activity functions are removed.
 *
 * Modified by Kirill Brazhnikov, 2026-12-05: the function headers use the
 * shorthand commands of misc/docs/Doxyfile.common (@p, @table, @row,
 * @endtable) and name the functions without backticks in @funcname.
 *
 * Modified by Kirill Brazhnikov, 2026-12-24: an instance without initial values
 * has no initializer, as C17 has no empty one; (void) for a function without
 * parameters.
 *
 * Modified by Kirill Brazhnikov, 2026-12-26: this file is a source now. It was
 * generated from config.yaml and misc/templates/glue.c.tpl, which are removed,
 * and was called glue_main_gen.c.
 */

/**
 * @file
 * The glue code of the components of a partition: the component
 * instances, their initialization and links, and the loop of their
 * activities.
 */

#include <lib/common.h>

    #include <ARINC_SENDER.h>
        ARINC_SENDER arinc_sender_1 = {
            .state = {
                .port_name = "UOUT",
                .port_direction = DESTINATION,
                // 14 + 20 + 8: the Ethernet, IPv4 and UDP headers.
                .overhead = 42,
                .port_max_message_size = 64,
                .is_queuing_port = 1,
                .q_port_max_nb_messages = 10,
            },

        };

    #include <UDP_IP_SENDER.h>
        UDP_IP_SENDER udp_ip_sender_1 = {
            .state = {
                .src_ip = IP_ADDR(192, 168, 56, 101),
                .src_port = 10002,
                .dst_ip = IP_ADDR(192, 168, 56, 1),
                .dst_port = 10003,
                .dst_mac = {0x08, 0x00, 0x27, 0x00, 0x88, 0xAD},
            },

        };

    #include <MAC_SENDER.h>
        MAC_SENDER mac_sender_1 = {
            .state = {
                .src_mac = {0x52, 0x54, 0x00, 0x01, 0x02, 0x03},
            },

        };

    #include <VIRTIO_NET_DEV.h>
        VIRTIO_NET_DEV virtio_net_dev_1 = {
            .state = {
                .pci_bus = 0,
                .pci_dev = 2,
                .pci_fn = 0,
            },

        };

    #include <ARP_ANSWERER.h>
        ARP_ANSWERER arp_answerer_1 = {
            .state = {
                .good_ips = {IP_ADDR(192, 168, 56, 101),IP_ADDR(192, 168, 56, 102)},
                .good_ips_len = 2,
                .src_mac = {0x52, 0x54, 0x00, 0x01, 0x02, 0x03},
            },

        };

    #include <MAC_RECEIVER.h>
        MAC_RECEIVER mac_receiver_1 = {
            .state = {
                .my_mac = {0x52, 0x54, 0x00, 0x01, 0x02, 0x03},
            },

        };

    #include <MAC_SENDER.h>
        MAC_SENDER mac_sender_2 = {
            .state = {
                .src_mac = {0x52, 0x54, 0x01, 0x01, 0x02, 0x03},
            },

        };

    #include <VIRTIO_NET_DEV.h>
        VIRTIO_NET_DEV virtio_net_dev_2 = {
            .state = {
                .pci_bus = 0,
                .pci_dev = 3,
                .pci_fn = 0,
            },

        };

    #include <ARP_ANSWERER.h>
        ARP_ANSWERER arp_answerer_2 = {
            .state = {
                .good_ips = {IP_ADDR(192, 168, 0, 101),IP_ADDR(192, 168, 0, 102)},
                .good_ips_len = 2,
                .src_mac = {0x52, 0x54, 0x01, 0x01, 0x02, 0x03},
            },

        };

    #include <MAC_RECEIVER.h>
        MAC_RECEIVER mac_receiver_2 = {
            .state = {
                .my_mac = {0x52, 0x54, 0x01, 0x01, 0x02, 0x03},
            },

        };

    #include <UDP_RECEIVER.h>
        UDP_RECEIVER udp_receiver;

    #include <ROUTER.h>
            port_ops_t router_array_for_portArray[2];
        ROUTER router = {
            .state = {
                .map_ip_port_to_idx = {{IP_ADDR(192, 168, 56, 101), 10001},{IP_ADDR(192, 168, 56, 102), 10005}},
                .map_ip_port_to_idx_len = 2,
            },

            .out = {
                .portArray = (void *)router_array_for_portArray,
            }
        };

    #include <ARINC_RECEIVER.h>
        ARINC_RECEIVER arinc_receiver_1 = {
            .state = {
                .port_name = "UIN",
                .port_direction = SOURCE,
                .port_max_message_size = 64,
                .is_queuing_port = 1,
                .q_port_max_nb_messages = 10,
            },

        };

    #include <ARINC_RECEIVER.h>
        ARINC_RECEIVER arinc_receiver_2 = {
            .state = {
                .port_name = "__test__",
            },

        };



/**
 * @funcname __components_init__
 *
 * @description
 * Initializes the components of the partition: each one, then the links
 * from their out ports to the in ports of other components.
 *
 * @globals
 * @table
 * @row{arinc_sender_1, ARINC_SENDER, The component instance arinc_sender_1}
 * @row{udp_ip_sender_1, UDP_IP_SENDER, The component instance udp_ip_sender_1}
 * @row{mac_sender_1, MAC_SENDER, The component instance mac_sender_1}
 * @row{virtio_net_dev_1, VIRTIO_NET_DEV, The component instance virtio_net_dev_1}
 * @row{arp_answerer_1, ARP_ANSWERER, The component instance arp_answerer_1}
 * @row{mac_receiver_1, MAC_RECEIVER, The component instance mac_receiver_1}
 * @row{mac_sender_2, MAC_SENDER, The component instance mac_sender_2}
 * @row{virtio_net_dev_2, VIRTIO_NET_DEV, The component instance virtio_net_dev_2}
 * @row{arp_answerer_2, ARP_ANSWERER, The component instance arp_answerer_2}
 * @row{mac_receiver_2, MAC_RECEIVER, The component instance mac_receiver_2}
 * @row{udp_receiver, UDP_RECEIVER, The component instance udp_receiver}
 * @row{router, ROUTER, The component instance router}
 * @row{arinc_receiver_1, ARINC_RECEIVER, The component instance arinc_receiver_1}
 * @row{arinc_receiver_2, ARINC_RECEIVER, The component instance arinc_receiver_2}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. Call @p{__ARINC_SENDER_init__()} with the argument @p{&arinc_sender_1}.
 * 2. Call @p{__UDP_IP_SENDER_init__()} with the argument @p{&udp_ip_sender_1}.
 * 3. Call @p{__MAC_SENDER_init__()} with the argument @p{&mac_sender_1}.
 * 4. Call @p{__VIRTIO_NET_DEV_init__()} with the argument @p{&virtio_net_dev_1}.
 * 5. Call @p{__ARP_ANSWERER_init__()} with the argument @p{&arp_answerer_1}.
 * 6. Call @p{__MAC_RECEIVER_init__()} with the argument @p{&mac_receiver_1}.
 * 7. Call @p{__MAC_SENDER_init__()} with the argument @p{&mac_sender_2}.
 * 8. Call @p{__VIRTIO_NET_DEV_init__()} with the argument @p{&virtio_net_dev_2}.
 * 9. Call @p{__ARP_ANSWERER_init__()} with the argument @p{&arp_answerer_2}.
 * 10. Call @p{__MAC_RECEIVER_init__()} with the argument @p{&mac_receiver_2}.
 * 11. Call @p{__UDP_RECEIVER_init__()} with the argument @p{&udp_receiver}.
 * 12. Call @p{__ROUTER_init__()} with the argument @p{&router}.
 * 13. Call @p{__ARINC_RECEIVER_init__()} with the argument @p{&arinc_receiver_1}.
 * 14. Call @p{__ARINC_RECEIVER_init__()} with the argument @p{&arinc_receiver_2}.
 * 15. Set @p{arinc_sender_1.out.portA.ops} to @p{&udp_ip_sender_1.in.portA.ops}.
 * 16. Set @p{arinc_sender_1.out.portA.owner} to @p{&udp_ip_sender_1}.
 * 17. Set @p{udp_ip_sender_1.out.portB.ops} to @p{&mac_sender_1.in.portA.ops}.
 * 18. Set @p{udp_ip_sender_1.out.portB.owner} to @p{&mac_sender_1}.
 * 19. Set @p{mac_sender_1.out.portB.ops} to @p{&virtio_net_dev_1.in.portA.ops}.
 * 20. Set @p{mac_sender_1.out.portB.owner} to @p{&virtio_net_dev_1}.
 * 21. Set @p{virtio_net_dev_1.out.portB.ops} to @p{&mac_receiver_1.in.portA.ops}.
 * 22. Set @p{virtio_net_dev_1.out.portB.owner} to @p{&mac_receiver_1}.
 * 23. Set @p{mac_receiver_1.out.port_ARP.ops} to @p{&arp_answerer_1.in.portA.ops}.
 * 24. Set @p{mac_receiver_1.out.port_ARP.owner} to @p{&arp_answerer_1}.
 * 25. Set @p{arp_answerer_1.out.portB.ops} to @p{&mac_sender_1.in.portA.ops}.
 * 26. Set @p{arp_answerer_1.out.portB.owner} to @p{&mac_sender_1}.
 * 27. Set @p{mac_receiver_1.out.port_UDP.ops} to @p{&udp_receiver.in.portA.ops}.
 * 28. Set @p{mac_receiver_1.out.port_UDP.owner} to @p{&udp_receiver}.
 * 29. Set @p{udp_receiver.out.portB.ops} to @p{&router.in.portA.ops}.
 * 30. Set @p{udp_receiver.out.portB.owner} to @p{&router}.
 * 31. Set @p{mac_sender_2.out.portB.ops} to @p{&virtio_net_dev_2.in.portA.ops}.
 * 32. Set @p{mac_sender_2.out.portB.owner} to @p{&virtio_net_dev_2}.
 * 33. Set @p{virtio_net_dev_2.out.portB.ops} to @p{&mac_receiver_2.in.portA.ops}.
 * 34. Set @p{virtio_net_dev_2.out.portB.owner} to @p{&mac_receiver_2}.
 * 35. Set @p{mac_receiver_2.out.port_ARP.ops} to @p{&arp_answerer_2.in.portA.ops}.
 * 36. Set @p{mac_receiver_2.out.port_ARP.owner} to @p{&arp_answerer_2}.
 * 37. Set @p{arp_answerer_2.out.portB.ops} to @p{&mac_sender_2.in.portA.ops}.
 * 38. Set @p{arp_answerer_2.out.portB.owner} to @p{&mac_sender_2}.
 * 39. Set @p{mac_receiver_2.out.port_UDP.ops} to @p{&udp_receiver.in.portA.ops}.
 * 40. Set @p{mac_receiver_2.out.port_UDP.owner} to @p{&udp_receiver}.
 * 41. Set @p{router.out.portArray[0].ops} to @p{&arinc_receiver_1.in.portA.ops}.
 * 42. Set @p{router.out.portArray[0].owner} to @p{&arinc_receiver_1}.
 * 43. Set @p{router.out.portArray[1].ops} to @p{&arinc_receiver_2.in.portA.ops}.
 * 44. Set @p{router.out.portArray[1].owner} to @p{&arinc_receiver_2}.
 *
 * @calls
 * - `__ARINC_SENDER_init__()`
 * - `__UDP_IP_SENDER_init__()`
 * - `__MAC_SENDER_init__()`
 * - `__VIRTIO_NET_DEV_init__()`
 * - `__ARP_ANSWERER_init__()`
 * - `__MAC_RECEIVER_init__()`
 * - `__MAC_SENDER_init__()`
 * - `__VIRTIO_NET_DEV_init__()`
 * - `__ARP_ANSWERER_init__()`
 * - `__MAC_RECEIVER_init__()`
 * - `__UDP_RECEIVER_init__()`
 * - `__ROUTER_init__()`
 * - `__ARINC_RECEIVER_init__()`
 * - `__ARINC_RECEIVER_init__()`
 */
void __components_init__(void)
{
            __ARINC_SENDER_init__(&arinc_sender_1);

            __UDP_IP_SENDER_init__(&udp_ip_sender_1);

            __MAC_SENDER_init__(&mac_sender_1);

            __VIRTIO_NET_DEV_init__(&virtio_net_dev_1);

            __ARP_ANSWERER_init__(&arp_answerer_1);

            __MAC_RECEIVER_init__(&mac_receiver_1);

            __MAC_SENDER_init__(&mac_sender_2);

            __VIRTIO_NET_DEV_init__(&virtio_net_dev_2);

            __ARP_ANSWERER_init__(&arp_answerer_2);

            __MAC_RECEIVER_init__(&mac_receiver_2);

            __UDP_RECEIVER_init__(&udp_receiver);

            __ROUTER_init__(&router);

            __ARINC_RECEIVER_init__(&arinc_receiver_1);

            __ARINC_RECEIVER_init__(&arinc_receiver_2);


        arinc_sender_1.out.portA.ops = &udp_ip_sender_1.in.portA.ops;
        arinc_sender_1.out.portA.owner = &udp_ip_sender_1;
        udp_ip_sender_1.out.portB.ops = &mac_sender_1.in.portA.ops;
        udp_ip_sender_1.out.portB.owner = &mac_sender_1;
        mac_sender_1.out.portB.ops = &virtio_net_dev_1.in.portA.ops;
        mac_sender_1.out.portB.owner = &virtio_net_dev_1;
        virtio_net_dev_1.out.portB.ops = &mac_receiver_1.in.portA.ops;
        virtio_net_dev_1.out.portB.owner = &mac_receiver_1;
        mac_receiver_1.out.port_ARP.ops = &arp_answerer_1.in.portA.ops;
        mac_receiver_1.out.port_ARP.owner = &arp_answerer_1;
        arp_answerer_1.out.portB.ops = &mac_sender_1.in.portA.ops;
        arp_answerer_1.out.portB.owner = &mac_sender_1;
        mac_receiver_1.out.port_UDP.ops = &udp_receiver.in.portA.ops;
        mac_receiver_1.out.port_UDP.owner = &udp_receiver;
        udp_receiver.out.portB.ops = &router.in.portA.ops;
        udp_receiver.out.portB.owner = &router;
        // The second virtio card.
        mac_sender_2.out.portB.ops = &virtio_net_dev_2.in.portA.ops;
        mac_sender_2.out.portB.owner = &virtio_net_dev_2;
        virtio_net_dev_2.out.portB.ops = &mac_receiver_2.in.portA.ops;
        virtio_net_dev_2.out.portB.owner = &mac_receiver_2;
        mac_receiver_2.out.port_ARP.ops = &arp_answerer_2.in.portA.ops;
        mac_receiver_2.out.port_ARP.owner = &arp_answerer_2;
        arp_answerer_2.out.portB.ops = &mac_sender_2.in.portA.ops;
        arp_answerer_2.out.portB.owner = &mac_sender_2;
        mac_receiver_2.out.port_UDP.ops = &udp_receiver.in.portA.ops;
        mac_receiver_2.out.port_UDP.owner = &udp_receiver;
        router.out.portArray[0].ops = &arinc_receiver_1.in.portA.ops;
        router.out.portArray[0].owner = &arinc_receiver_1;
        router.out.portArray[1].ops = &arinc_receiver_2.in.portA.ops;
        router.out.portArray[1].owner = &arinc_receiver_2;

}

/**
 * @funcname __components_activity__
 *
 * @description
 * The loop of the partition's components: forever, one step of the
 * activity of each component in turn.
 *
 * @globals
 * @table
 * @row{arinc_sender_1, ARINC_SENDER, The component instance arinc_sender_1}
 * @row{udp_ip_sender_1, UDP_IP_SENDER, The component instance udp_ip_sender_1}
 * @row{mac_sender_1, MAC_SENDER, The component instance mac_sender_1}
 * @row{virtio_net_dev_1, VIRTIO_NET_DEV, The component instance virtio_net_dev_1}
 * @row{arp_answerer_1, ARP_ANSWERER, The component instance arp_answerer_1}
 * @row{mac_receiver_1, MAC_RECEIVER, The component instance mac_receiver_1}
 * @row{mac_sender_2, MAC_SENDER, The component instance mac_sender_2}
 * @row{virtio_net_dev_2, VIRTIO_NET_DEV, The component instance virtio_net_dev_2}
 * @row{arp_answerer_2, ARP_ANSWERER, The component instance arp_answerer_2}
 * @row{mac_receiver_2, MAC_RECEIVER, The component instance mac_receiver_2}
 * @row{udp_receiver, UDP_RECEIVER, The component instance udp_receiver}
 * @row{router, ROUTER, The component instance router}
 * @row{arinc_receiver_1, ARINC_RECEIVER, The component instance arinc_receiver_1}
 * @row{arinc_receiver_2, ARINC_RECEIVER, The component instance arinc_receiver_2}
 * @endtable
 *
 * @locals
 * None.
 *
 * @hlr
 *
 * @llr
 *
 * @design
 * 1. While @p 1 is true:
 *    1. Call @p{__ARINC_SENDER_activity__()} with the
 *       argument @p{&arinc_sender_1}.
 *    2. Call @p{__UDP_IP_SENDER_activity__()} with the
 *       argument @p{&udp_ip_sender_1}.
 *    3. Call @p{__MAC_SENDER_activity__()} with the
 *       argument @p{&mac_sender_1}.
 *    4. Call @p{__VIRTIO_NET_DEV_activity__()} with the
 *       argument @p{&virtio_net_dev_1}.
 *    5. Call @p{__ARP_ANSWERER_activity__()} with the
 *       argument @p{&arp_answerer_1}.
 *    6. Call @p{__MAC_RECEIVER_activity__()} with the
 *       argument @p{&mac_receiver_1}.
 *    7. Call @p{__MAC_SENDER_activity__()} with the
 *       argument @p{&mac_sender_2}.
 *    8. Call @p{__VIRTIO_NET_DEV_activity__()} with the
 *       argument @p{&virtio_net_dev_2}.
 *    9. Call @p{__ARP_ANSWERER_activity__()} with the
 *       argument @p{&arp_answerer_2}.
 *    10. Call @p{__MAC_RECEIVER_activity__()} with the
 *       argument @p{&mac_receiver_2}.
 *    11. Call @p{__UDP_RECEIVER_activity__()} with the
 *       argument @p{&udp_receiver}.
 *    12. Call @p{__ROUTER_activity__()} with the
 *       argument @p{&router}.
 *    13. Call @p{__ARINC_RECEIVER_activity__()} with the
 *       argument @p{&arinc_receiver_1}.
 *    14. Call @p{__ARINC_RECEIVER_activity__()} with the
 *       argument @p{&arinc_receiver_2}.
 *
 * @calls
 * - `__ARINC_SENDER_activity__()`
 * - `__UDP_IP_SENDER_activity__()`
 * - `__MAC_SENDER_activity__()`
 * - `__VIRTIO_NET_DEV_activity__()`
 * - `__ARP_ANSWERER_activity__()`
 * - `__MAC_RECEIVER_activity__()`
 * - `__MAC_SENDER_activity__()`
 * - `__VIRTIO_NET_DEV_activity__()`
 * - `__ARP_ANSWERER_activity__()`
 * - `__MAC_RECEIVER_activity__()`
 * - `__UDP_RECEIVER_activity__()`
 * - `__ROUTER_activity__()`
 * - `__ARINC_RECEIVER_activity__()`
 * - `__ARINC_RECEIVER_activity__()`
 */
void __components_activity__(void)
{
    while (1) {
                __ARINC_SENDER_activity__(&arinc_sender_1);
                __UDP_IP_SENDER_activity__(&udp_ip_sender_1);
                __MAC_SENDER_activity__(&mac_sender_1);
                __VIRTIO_NET_DEV_activity__(&virtio_net_dev_1);
                __ARP_ANSWERER_activity__(&arp_answerer_1);
                __MAC_RECEIVER_activity__(&mac_receiver_1);
                __MAC_SENDER_activity__(&mac_sender_2);
                __VIRTIO_NET_DEV_activity__(&virtio_net_dev_2);
                __ARP_ANSWERER_activity__(&arp_answerer_2);
                __MAC_RECEIVER_activity__(&mac_receiver_2);
                __UDP_RECEIVER_activity__(&udp_receiver);
                __ROUTER_activity__(&router);
                __ARINC_RECEIVER_activity__(&arinc_receiver_1);
                __ARINC_RECEIVER_activity__(&arinc_receiver_2);
    }

}
