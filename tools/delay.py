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
        if len(data) in (9, 25):
            seq = int.from_bytes(data[:8], "big")
            # Keep tick 145 and the following one-byte leave in order.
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
        print(f"UDP 45–75 ms each way, forwarded {self.forwarded}, dropped {self.lost} "
              "(client to host, host to client)")

    def close(self):
        for endpoint in self.players:
            endpoint.close()
