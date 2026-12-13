/* The chips this port drives, in the names the imported code tests.
 *
 * The code from ch32-riscv-ug selects its backends with CH32RV_SERIES_* and
 * CH32RV_PART_*; this core passes the WCH SDK's chip class instead
 * (-DCH32V20x_D8W, from boards.txt build.chip and the PlatformIO board), or
 * its own series (-DCH32V4x7, which the imported code already tests). Plain
 * preprocessor: lwipopts.h includes it too, so lwIP's C sources see it. */
#pragma once

#if defined(CH32V20x_D8W) && !defined(CH32RV_SERIES_CH32V208)
#define CH32RV_SERIES_CH32V208 1 /* CH32V208: the 10M MAC and PHY */
#elif defined(CH32V20x_D8) && !defined(CH32RV_PART_CH32V203RBT6)
#define CH32RV_PART_CH32V203RBT6 1 /* CH32V203RB: the same 10M MAC and PHY */
#elif defined(CH32V30x_C) && !defined(CH32RV_SERIES_CH32V307)
/* CH32V307: the Synopsys MAC with the internal 10M PHY. Only V307 boards
 * pass CH32V30x_C (boards.txt build.chip, the PlatformIO boards); the V303
 * has no MAC and the V305 only its external-PHY interfaces. */
#define CH32RV_SERIES_CH32V307 1
#endif

/* The Ethernet backend. Here rather than in NetworkEthernet.h so that the
 * backend files include the Arduino headers only when they are compiled: an
 * empty file that includes IPAddress.h still links a constructor for its
 * INADDR_NONE. */
#if defined(CH32V4x7) || defined(CH32RV_SERIES_CH32H417) ||                    \
    defined(CH32RV_SERIES_CH32V407) || defined(CH32RV_SERIES_CH32V467) ||      \
    defined(CH32RV_SERIES_CH32V307) || defined(CH32RV_SERIES_CH32V317)
#define NETWORK_ETHERNET 1
#define NETWORK_ETHERNET_GMAC 1 /* NetworkEthernet.cpp */
#elif defined(CH32RV_SERIES_CH32V208) || defined(CH32RV_PART_CH32V203RBT6)
#define NETWORK_ETHERNET 1
#define NETWORK_ETHERNET_10M                                                   \
  1 /* NetworkEthernet10m.cpp: the CH57x-style 10M MAC */
#endif

/* The 96-bit unique ID's first two words: the default MAC address and the
 * random seed come from them. */
#if defined(CH32V4x7) || defined(CH32RV_SERIES_CH32V208) ||                    \
    defined(CH32RV_PART_CH32V203RBT6) || defined(CH32RV_SERIES_CH32V307)
#define CH32RV_ESIG_UNIID1_ADDR 0x1ffff7e8u
#define CH32RV_ESIG_UNIID2_ADDR 0x1ffff7ecu
#endif
