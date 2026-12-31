"""Loopback-only transport for the graphical recovery test."""
import heapq
import select
import socket
import time


class DelayedLink:
    """Keep clients on separate endpoints and vary delay in both directions."""

    def __init__(self, host_port):
        self.host = ("127.0.0.1", int(host_port))
        self.players = {}
        self.queue = []
        self.queued = 0
        self.lost = [0, 0]
        self.forwarded = [0, 0]
        self.last_updates = set()
        self.results = {}
        self.receipts = set()
        self.unacknowledged = None

    def add_seat(self):
        endpoint = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        self.players[endpoint] = None
        endpoint.bind(("127.0.0.1", 0))
        return endpoint

    def _receive(self, endpoint):
        data, sender = endpoint.recvfrom(64)
        player = self.players[endpoint]
        if sender == self.host:
            target, direction = player, 1
        elif sender == player:
            target, direction = self.host, 0
        else:
            return
        if not target:
            return
        delay_ms = 60
        # Lose the final ordinary update and two results per seat. Only a
        # repeated, self-contained result can complete this match correctly.
        if direction == 1 and len(data) == 26 and data[25] == 67:
            self.results[endpoint] = self.results.get(endpoint, 0) + 1
            if self.results[endpoint] <= 2:
                self.lost[direction] += 1
                return
        if direction == 0 and len(data) == 10 and data[9] == 68:
            self.receipts.add(endpoint)
            if data[8] == 1:
                self.unacknowledged = endpoint
                self.lost[direction] += 1
                return
        if len(data) in (9, 25):
            seq = int.from_bytes(data[:8], "big")
            if direction == 1 and seq == 145:
                self.last_updates.add(endpoint)
                self.lost[direction] += 1
                return
            if seq < 145:
                if seq and seq % (11 if direction else 13) == 0:
                    self.lost[direction] += 1
                    return
                delay_ms = 45 + (seq * 17 + direction * 7) % 31
        self.queued += 1
        due = time.monotonic() + delay_ms / 1000
        heapq.heappush(self.queue, (due, self.queued, endpoint, target, data, direction))

    def pump(self, duration):
        end = time.monotonic() + duration
        while True:
            now = time.monotonic()
            while self.queue and self.queue[0][0] <= now:
                _, _, endpoint, target, data, direction = heapq.heappop(self.queue)
                endpoint.sendto(data, target)
                self.forwarded[direction] += 1
            if now >= end:
                return
            wake = min(end, self.queue[0][0]) if self.queue else end
            for endpoint in select.select(list(self.players), [], [], wake - now)[0]:
                self._receive(endpoint)

    def finish(self):
        self.pump(0.25)
        if min(self.lost) == 0 or min(self.forwarded) < 80:
            raise RuntimeError("Insufficient traffic through the delayed link")
        if self.last_updates != set(self.players) or self.receipts != set(self.players):
            raise RuntimeError("Did not lose the last update and receive both closing receipts")
        if any(self.results.get(ep, 0) < 3 for ep in self.players):
            raise RuntimeError("Missing server retries for a lost result")
        if self.results.get(self.unacknowledged) != 12:
            raise RuntimeError("The host did not bound retries for the lost receipt")
        print("Recovered both final results after dropping the last update and two results per seat")
        print(f"UDP 45–75 ms each way, forwarded {self.forwarded}, dropped {self.lost} "
              "(client to host, host to client)")

    def close(self):
        for endpoint in self.players:
            endpoint.close()
