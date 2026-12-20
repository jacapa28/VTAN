head -c 64 /dev/urandom > test.key
ip netns exec A ./vpn 192.168.50.2 A < test.key