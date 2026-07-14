unsigned long startTime;
const int ledPin = LED_BUILTIN;

#define MAX_ROUTES 5
#define MAX_ARP 5
#define MAX_BLOCK 3
#define BUFFER_SIZE 64

char routeDest[MAX_ROUTES][16];
char routeVia[MAX_ROUTES][6];
int routeCount = 0;

char arpIP[MAX_ARP][16];
char arpMAC[MAX_ARP][18];
int arpCount = 0;

char blockList[MAX_BLOCK][16];
int blockCount = 0;

int defaultTTL = 5;
int packetCounter = 0;

char inputBuffer[BUFFER_SIZE];
int bufferIndex = 0;

void routeAdd(const char* dest, const char* via);
void routeList();
void arpAdd(const char* ip, const char* mac);
void arpShow();
void processSend(const char* destIP, const char* data);

void setup() {
  Serial.begin(9600);
  Serial.println(F("=============INITIALIZING=============="));
  
  pinMode(ledPin, OUTPUT);
  startTime = millis();

  int blinkCount = 0;
  while (blinkCount < 3) {
    digitalWrite(ledPin, HIGH);
    delay(500);
    digitalWrite(ledPin, LOW);
    delay(500);
    blinkCount++;
  }

  digitalWrite(ledPin, HIGH);
  routeAdd("0.0.0.0", "eth0");

  Serial.println(F("  NETWORK ROUTER SIMULATOR"));
  Serial.println(F("  ROUTE ADD <dest> <via>   - Add route"));
  Serial.println(F("  ROUTE LIST               - Show routing table"));
  Serial.println(F("  ARP ADD <IP> <MAC>       - Add ARP entry"));
  Serial.println(F("  ARP SHOW                 - Show ARP cache"));
  Serial.println(F("  ACL ADD <IP>             - Block an IP"));
  Serial.println(F("  ACL LIST                 - Show blocked IPs"));
  Serial.println(F("  SEND <destIP> <data>     - Send a packet"));
  Serial.println(F("  TTL <value>              - Set default TTL"));
  Serial.println(F("  PORT_ON, PORT_OFF, PING, UPTIME, STATUS, STATS, HELP"));
  Serial.println(F("=================================================="));
  Serial.print(F("Router> "));
}

void loop() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    
    if (c == '\n') {
      inputBuffer[bufferIndex] = '\0';
      
      if (bufferIndex > 0) {
        processCommand();
      }
      
      bufferIndex = 0;
      Serial.print(F("Router> "));
    }
    else if (c == '\r') {
    }
    else if (bufferIndex < BUFFER_SIZE - 1) {
      inputBuffer[bufferIndex++] = c;
    }
  }
}

void processCommand() {
  packetCounter++;
  
  char* command = strtok(inputBuffer, " ");
  if (command == NULL) {
    return;
  }

  char* args = strtok(NULL, "");
  if (args != NULL) {
    int len = strlen(args);
    while (len > 0 && (args[len-1] == ' ' || args[len-1] == '\r' || args[len-1] == '\n')) {
      args[len-1] = '\0';
      len--;
    }
  }

  if (strcmp(command, "ROUTE") == 0) {
    if (args == NULL) {
      Serial.println(F(">> NACK: Usage: ROUTE ADD <dest> <via> or ROUTE LIST"));
    } else if (strncmp(args, "ADD ", 4) == 0) {
      char* dest = args + 4;
      char* via = strchr(dest, ' ');
      if (via != NULL) {
        *via = '\0';
        via++;
        while (*via == ' ') via++;
        routeAdd(dest, via);
        Serial.println(F(">> ACK: Route added."));
      } else {
        Serial.println(F(">> NACK: Usage: ROUTE ADD <dest> <via>"));
      }
    } else if (strcmp(args, "LIST") == 0) {
      routeList();
    } else {
      Serial.println(F(">> NACK: Unknown ROUTE subcommand. Try LIST or ADD."));
    }
  }

  else if (strcmp(command, "ARP") == 0) {
    if (args == NULL) {
      Serial.println(F(">> NACK: Usage: ARP ADD <IP> <MAC> or ARP SHOW"));
    } else if (strncmp(args, "ADD ", 4) == 0) {
      char* ip = args + 4;
      char* mac = strchr(ip, ' ');
      if (mac != NULL) {
        *mac = '\0';
        mac++;
        while (*mac == ' ') mac++;
        arpAdd(ip, mac);
        Serial.println(F(">> ACK: ARP entry added."));
      } else {
        Serial.println(F(">> NACK: Usage: ARP ADD <IP> <MAC>"));
      }
    } else if (strcmp(args, "SHOW") == 0) {
      arpShow();
    } else {
      Serial.println(F(">> NACK: Unknown ARP subcommand. Try SHOW or ADD."));
    }
  }

  else if (strcmp(command, "ACL") == 0) {
    if (args == NULL) {
      Serial.println(F(">> NACK: Usage: ACL ADD <IP> or ACL LIST"));
    } else if (strncmp(args, "ADD ", 4) == 0) {
      char* ip = args + 4;
      if (blockCount < MAX_BLOCK) {
        strcpy(blockList[blockCount], ip);
        blockCount++;
        Serial.println(F(">> ACK: IP blocked."));
      } else {
        Serial.println(F(">> NACK: Block list full (max 3)."));
      }
    } else if (strcmp(args, "LIST") == 0) {
      Serial.print(F(">> ACK: Blocked IPs: "));
      if (blockCount == 0) Serial.print(F("(None)"));
      for (int i = 0; i < blockCount; i++) {
        Serial.print(blockList[i]);
        if (i < blockCount - 1) Serial.print(F(", "));
      }
      Serial.println();
    } else {
      Serial.println(F(">> NACK: Unknown ACL subcommand. Try ADD or LIST."));
    }
  }

  else if (strcmp(command, "SEND") == 0) {
    if (args == NULL) {
      Serial.println(F(">> NACK: Usage: SEND <destIP> <data>"));
    } else {
      char* destIP = args;
      char* data = strchr(destIP, ' ');
      if (data != NULL) {
        *data = '\0';
        data++;
        while (*data == ' ') data++;
        processSend(destIP, data);
      } else {
        Serial.println(F(">> NACK: Usage: SEND <destIP> <data>"));
      }
    }
  }

  else if (strcmp(command, "TTL") == 0) {
    if (args == NULL) {
      Serial.println(F(">> NACK: Usage: TTL <value>"));
    } else {
      int val = atoi(args);
      if (val > 0 && val < 255) {
        defaultTTL = val;
        Serial.print(F(">> ACK: Default TTL set to "));
        Serial.println(val);
      } else {
        Serial.println(F(">> NACK: TTL must be between 1 and 254."));
      }
    }
  }

  else if (strcmp(command, "STATS") == 0) {
    Serial.print(F(">> ACK: Total packets processed: "));
    Serial.println(packetCounter);
  }

  else if (strcmp(command, "PORT_ON") == 0) {
    digitalWrite(ledPin, HIGH);
    Serial.println(F(">> ACK: Port Activated. LED is ON."));
  }

  else if (strcmp(command, "PORT_OFF") == 0) {
    digitalWrite(ledPin, LOW);
    Serial.println(F(">> ACK: Port Deactivated. LED is OFF."));
  }

  else if (strcmp(command, "PING") == 0) {
    Serial.println(F(">> ACK: PONG! Server is reachable."));
    Serial.println(F("   (Round-trip time: <1ms over USB)"));
  }

  else if (strcmp(command, "UPTIME") == 0) {
    unsigned long uptime = (millis() - startTime) / 1000;
    Serial.print(F(">> ACK: Server Uptime = "));
    Serial.print(uptime);
    Serial.println(F(" seconds."));
  }

  else if (strcmp(command, "STATUS") == 0) {
    if (digitalRead(ledPin) == HIGH) {
      Serial.println(F(">> ACK: Current Port Status = ACTIVE (ON)"));
    } else {
      Serial.println(F(">> ACK: Current Port Status = INACTIVE (OFF)"));
    }
  }

  else if (strcmp(command, "HELP") == 0) {
    Serial.println(F(">> ACK: Commands: ROUTE, ARP, ACL, SEND, TTL, PORT_ON, PORT_OFF, PING, UPTIME, STATUS, STATS, HELP"));
  }

  else if (strcmp(command, "") == 0) {
  } else {
    Serial.print(F(">> NACK: Invalid command '"));
    Serial.print(command);
    Serial.println(F("'. Type HELP for options."));
  }
}

void routeAdd(const char* dest, const char* via) {
  if (routeCount < MAX_ROUTES) {
    strcpy(routeDest[routeCount], dest);
    strcpy(routeVia[routeCount], via);
    routeCount++;
  } else {
    Serial.println(F(">> NACK: Routing table full (max 5)."));
  }
}

void routeList() {
  Serial.println(F(">> ACK: Routing Table:"));
  Serial.println(F("   Destination     Via/Interface"));
  Serial.println(F("   --------------  -------------"));
  for (int i = 0; i < routeCount; i++) {
    Serial.print(F("   "));
    Serial.print(routeDest[i]);
    for (int j = strlen(routeDest[i]); j < 16; j++) Serial.print(' ');
    Serial.print(F("  "));
    Serial.println(routeVia[i]);
  }
}

void arpAdd(const char* ip, const char* mac) {
  if (arpCount < MAX_ARP) {
    strcpy(arpIP[arpCount], ip);
    strcpy(arpMAC[arpCount], mac);
    arpCount++;
  } else {
    Serial.println(F(">> NACK: ARP cache full (max 5)."));
  }
}

void arpShow() {
  Serial.println(F(">> ACK: ARP Cache:"));
  Serial.println(F("   IP Address      MAC Address"));
  Serial.println(F("   --------------  ----------------"));
  for (int i = 0; i < arpCount; i++) {
    Serial.print(F("   "));
    Serial.print(arpIP[i]);
    for (int j = strlen(arpIP[i]); j < 16; j++) Serial.print(' ');
    Serial.print(F("  "));
    Serial.println(arpMAC[i]);
  }
}

void processSend(const char* destIP, const char* data) {
  for (int i = 0; i < blockCount; i++) {
    if (strcmp(blockList[i], destIP) == 0) {
      Serial.print(F(">> DROPPED: Packet to "));
      Serial.print(destIP);
      Serial.println(F(" is BLOCKED by ACL."));
      digitalWrite(ledPin, LOW);
      return;
    }
  }

  const char* outInterface = "unknown";
  bool routeFound = false;
  
  for (int i = 0; i < routeCount; i++) {
    if (strcmp(routeDest[i], "0.0.0.0") == 0) {
      outInterface = routeVia[i];
      routeFound = true;
      break;
    }
    
    int len = strlen(routeDest[i]) - 1;
    if (len > 0 && strncmp(destIP, routeDest[i], len) == 0) {
      outInterface = routeVia[i];
      routeFound = true;
      break;
    }
  }
  
  if (!routeFound) {
    Serial.println(F(">> NACK: No route to host. Packet dropped."));
    digitalWrite(ledPin, LOW);
    return;
  }

  int ttl = defaultTTL;
  ttl--;

  if (ttl <= 0) {
    Serial.println(F(">> NACK: TTL Expired! Packet dropped (ICMP Time Exceeded)."));
    digitalWrite(ledPin, LOW);
    return;
  }

  digitalWrite(ledPin, HIGH);
  delay(100);
  digitalWrite(ledPin, LOW);
  delay(50);
  digitalWrite(ledPin, HIGH);
  delay(100);
  digitalWrite(ledPin, LOW);

  Serial.print(F(">> ACK: Packet forwarded OUT via "));
  Serial.print(outInterface);
  Serial.print(F(" | Dest: "));
  Serial.print(destIP);
  Serial.print(F(" | Data: "));
  Serial.print(data);
  Serial.print(F(" | Remaining TTL: "));
  Serial.println(ttl);
}