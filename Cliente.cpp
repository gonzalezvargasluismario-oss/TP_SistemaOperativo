#include <iostream>
#include <thread>
#include <winsock2.h>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

void recibir(SOCKET sock) {
    char buffer[1024];

    while (true) {
        int bytes = recv(sock, buffer, 1023, 0);

        if (bytes <= 0) {
            cout << "Desconectado del servidor\n";
            break;
        }

        buffer[bytes] = '\0';
        cout << buffer << endl;
    }
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in serv;
    serv.sin_family = AF_INET;
    serv.sin_port = htons(8080);
    serv.sin_addr.s_addr = inet_addr("127.0.0.1");

    if (connect(sock, (sockaddr*)&serv, sizeof(serv)) != 0) {
        cout << "Error al conectar\n";
        return 1;
    }

    string nombre;
    cout << "Nombre: ";
    cin >> nombre;

    send(sock, nombre.c_str(), nombre.size(), 0);

    thread t(recibir, sock);

    while (true) {
        string input;
        cin >> input;

        if (input == "buzz") {
            string msg = "BUZZ|" + nombre;
            send(sock, msg.c_str(), msg.size(), 0);
        } else {
            string msg = "ANSWER|" + input;
            send(sock, msg.c_str(), msg.size(), 0);
        }
    }

    closesocket(sock);
    WSACleanup();
}