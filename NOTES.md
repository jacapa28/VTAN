# use authenticated encryption to prevent people from sending junk.
vpn needs to ensure it is a valid user sending data. use AEAD scheme
use counter 1, 2, 3... as AD to keep track of nonce

- should not accept a repeat nonce to prevent replay attack
- vpn needs to keep track of last sent nonce 

# how to handle packets coming out of order
- vpn expecting packet 10, packet 11 gets there first and still needs to accept
- can check its larger than all sent packets
- expecting 10, receives 11, but then drops 10. needs to track if recent packet numbers were ever actually received. use a fixed window to check recent numbers

# how the base networking works
ethernet takes packets and puts them on a network card which sends them out on a cable;
program needs to take packets from a socket and move them to an interface it can read from.

# if the vpn crashes, packets will still be traveling. they would just go unprotected

# current status of replying to pings
when i set tun0 to 10.0.0.1/24, it is the interface for packets addressed to 10.0.0.x
so when i ping 10.0.0.3 in another terminal:
1. my program receives a packet from ping addressed to 10.0.0.3
2. my program swaps the addresses and now sends a request to 10.0.0.1
3. my kernel gets the request, formulates a reply, and sends it to 10.0.0.3
4. my program receives a reply, swaps the addresses again, and sends it to 10.0.0.3
in the end, ping is happy because it receives a reply. didn't expect that.


# new current status
main sets up a tun, socket, local, and peer addresses
continuously checks if new packets are trying to leave and being captured by tun, or new
ones have come in through the socket at the local address. handles by either sending to
peer address through socket, or by handing incoming traffic to the tun so the kernel can
handle it. manages checking through poll.h