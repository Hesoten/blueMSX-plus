# Network

blueMSX+ has two ways to connect the MSX to a network: with the SM-X WiFi cartridge, and with the ObsoNET cartridge. With either one, MSX programs can communicate with the Internet and with devices on the LAN through the PC's network.

## Comparison of the connection methods { #comparison }

| | SM-X WiFi | ObsoNET |
| --- | --- | --- |
| Original device | The ESP (ESP8266 or ESP32) for Wi-Fi on the SM-X (a model that implements the MSX functions with an FPGA) | An Ethernet cartridge whose hardware was developed by Daniel Berdugo and whose BIOS was developed by Nestor Soriano. It uses a Realtek RTL8019AS |
| What MSX programs use | TCP-IP UNAPI. The BIOS by ducasp (`ESPUNAPI_IO.rom`) installs it when the MSX starts | The ObsoNET BIOS. TCP/IP is handled by TCP/IP software on the MSX (such as InterNestor Lite) |
| Preparation on the PC | None needed | You need to install a packet capture driver and select the network adapter to use |
| How it communicates | blueMSX+ opens connections with the PC's network functions. The MSX receives the PC's LAN address as its own IP address | Ethernet frames that the MSX sends and receives are sent and received as they are through the selected adapter |
| Main use | Using programs that support TCP-IP UNAPI (such as HGET) | Using software for ObsoNET or TCP/IP software on the MSX |

## SM-X WiFi { #sm-x-wifi }

The steps to use it are as follows.

1. From the [UNAPI_BIOS_CUSTOM_ESP_V2 folder](https://github.com/ducasp/MSX-Development/tree/master/UNAPI_BIOS_CUSTOM_ESP_V2) of ducasp's MSX-Development repository, download `ESPUNAPI_IO.rom` and place it in the `Machines/Shared Roms/` folder (see [Files to place in Shared Roms](overview.md#shared-roms))
2. Select [File] → [Cartridge Slot 1] (or [Cartridge Slot 2]) → [Insert Special] → [SM-X WiFi]

Only one SM-X WiFi can be inserted.

### Connections from other devices { #connections-from-other-devices }

By default, connections that an MSX program listens for (passive TCP) accept only connections to 127.0.0.1 from the PC running blueMSX+. Connections to the PC's LAN address are refused (for example, when an FTP client on the MSX uses active mode, an FTP server on the PC cannot open the data connection). UDP data is received only from that PC, from hosts the MSX has sent to, and from subnets the MSX has sent broadcasts to.

To accept other connections, check [Options] → [Ethernet Interface] → [Accept Connections from Other Devices] (off by default). The change applies to connections that an MSX program starts listening for after the change. This setting has no effect on ObsoNET.

When this is checked and an MSX program listens for a connection, the Windows Firewall prompt may appear. To connect from other devices, allow blueMSX+ to communicate. The permission is recorded for each location of the executable, so if you move the blueMSX+ folder, the prompt may appear again.

### TLS { #tls }

MSX programs can use TLS 1.2 for connections from the MSX (for example, when HGET opens an `https://` URL). If the program asks for it, the server certificate is verified with the Windows certificate store. The following servers cannot be connected to:

- Servers that use only TLS 1.3, or only old ciphers (such as 3DES or RC4)
- Servers that need a root certificate Windows has not obtained yet (when the certificate is verified)
- Servers that need the host name, when connecting with HGET's `/u` option (which skips certificate verification). In this case HGET does not send the host name

MSX programs cannot listen for TLS connections.

### Rewind, maximum speed and snapshots { #rewind-maximum-speed-and-snapshots }

While the network is in use and right after it was used, rewind and stepping back frames cannot be used, and "Rewind is not available while the network is in use or right after it was used." is shown. When communication ends, they can be used again, but you cannot go back to a point before the communication.

Even when running at maximum speed, the emulation runs at normal speed while an MSX program is waiting for network data or a connection. MSX programs count waiting time in emulated time, so at maximum speed they may time out before the other side's response arrives.

Snapshots (saving and restoring the machine state) that AI agents use through the [MCP server](../features/mcp-server.md) cannot be used while an MSX program has a connection open or while a host name is being resolved.

Reference links:

- [UNAPI_BIOS_CUSTOM_ESP_V2 (ducasp)](https://github.com/ducasp/MSX-Development/tree/master/UNAPI_BIOS_CUSTOM_ESP_V2)
- [OCM-PLD (gnogni)](https://github.com/gnogni/ocm-pld-dev)

## ObsoNET { #ethernet }

The steps to use it are as follows.

1. Install a packet capture driver (such as [Npcap](https://npcap.com/), or [WinPcap](https://www.winpcap.org/), which is no longer developed) on the PC, and restart blueMSX+. For Npcap, check "Install Npcap in WinPcap API-compatible Mode" during installation so that `PACKET.DLL` is placed in the Windows system folder. blueMSX+ loads `PACKET.DLL` at startup and looks for adapters it can use. If it cannot be loaded, only [None] is shown for the adapter in the next step, and ObsoNET is not connected to the network
2. With emulation stopped, select the adapter to use from [Options] → [Ethernet Interface]. Adapters are shown by MAC address and IP address
3. Insert the ObsoNET ROM image as a ROM cartridge, selecting [Obsonet] in the [ROM Type] field of the insert dialog, and start emulation

Right after ObsoNET sends data to the network, rewind and stepping back frames cannot be used (see [When rewind is not available](../features/rewind.md#when-not-available)).

Reference links:

- [ObsoNET (Daniel Berdugo's blog)](https://obsonet.blogspot.com)
