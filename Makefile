all: producer consumer

producer: producer.cpp
	g++ -o producer producer.cpp -lrt

consumer: consumer.cpp
	g++ -o consumer consumer.cpp -lrt

clean:
	rm -f producer consumer