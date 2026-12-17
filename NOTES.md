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

