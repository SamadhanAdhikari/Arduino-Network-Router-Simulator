# 🌐 Arduino Network Router Simulator

A lightweight, memory-optimized network router simulator built for the Arduino Uno. This project simulates core routing, switching, and security functions over a USB serial connection—perfect for demonstrating computer networking concepts.

## 🚀 Features

- **Routing Table (Layer 3)** – Add and list static routes (`ROUTE ADD`, `ROUTE LIST`).
- **ARP Cache (Layer 2)** – Manually add ARP entries to simulate IP-to-MAC resolution (`ARP ADD`, `ARP SHOW`).
- **Access Control List (ACL)** – Firewall functionality to block specific destination IPs (`ACL ADD`, `ACL LIST`).
- **Packet Forwarding** – Simulate sending data packets. The router performs a 3-step check: Firewall → Route Lookup → TTL Decrement.
- **Time-To-Live (TTL)** – Prevents infinite routing loops by decrementing a hop counter. Dropped packets simulate ICMP "Time Exceeded" errors.
- **Visual Feedback** – The built-in LED blinks twice to represent physical bits leaving a network port.
- **Statistics & Monitoring** – Uptime tracking and total packet counters.

## 🛠️ Hardware Requirements

- 1x Arduino Uno (or any ATmega328P board)
- 1x USB Cable (for serial communication)
- *(Optional: 1x External LED + Resistor on Pin 13 for visual effect)*

## 💻 How to Use

1. Upload the code to your Arduino Uno.
2. Open the **Serial Monitor** (Tools > Serial Monitor) at **9600 baud**.
3. Type the following commands to test the router:

```bash
# View the routing table
ROUTE LIST

# Add a new route to a network
ROUTE ADD 192.168.1.0 eth1

# Add an ARP entry (map IP to MAC address)
ARP ADD 10.0.0.5 AA:BB:CC:DD:EE:01

# Show the ARP cache
ARP SHOW

# Block an IP (Firewall / ACL)
ACL ADD 10.0.0.5

# Send a packet to a destination
SEND 192.168.1.10 HelloWorld
SEND 10.0.0.5 ThisWillBeBlocked

# Simulate packet loss (TTL Expiration)
TTL 1
SEND 192.168.1.10 TestTTL
