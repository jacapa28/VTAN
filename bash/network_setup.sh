ip netns add A
ip netns add B
ip link add vethA type veth peer name vethB
ip link set vethA netns A
ip link set vethB netns B
ip -n A addr add 192.168.50.1/24 dev vethA
ip -n B addr add 192.168.50.2/24 dev vethB
ip -n A link set vethA up
ip -n B link set vethB up