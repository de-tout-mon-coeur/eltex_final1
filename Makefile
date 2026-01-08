all:
	gcc client1.c -o client1
	gcc client2.c -o client2

	gcc server.c -o server

clean:
	rm -f client1 client2 server
