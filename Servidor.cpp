#include <iostream>
#include <vector>
#include <thread>
#include <winsock2.h>
#include <windows.h>
#include <mutex>

#pragma comment(lib, "ws2_32.lib")

using namespace std;

struct Cliente {
    SOCKET socket;
    string nombre;
    int puntos = 0;
};

vector<Cliente> clientes;
mutex mtx;

bool buzzer_presionado = false;
string turno_actual = "";

vector<pair<string, string>> preguntas = {
    {"Capital de Paraguay?", "Asuncion"},
    {"2+2?", "4"},
    {"Color del cielo?", "azul"}
};

void enviarATodos(const string &msg) {
    lock_guard<mutex> lock(mtx);
    for (auto &c : clientes) {
        send(c.socket, msg.c_str(), msg.size(), 0);
    }
}

void manejarCliente(SOCKET clientSocket) {
    char buffer[1024];

    // recibir nombre
    int bytes = recv(clientSocket, buffer, 1023, 0);
    if (bytes <= 0) {
        closesocket(clientSocket);
        return;
    }

    buffer[bytes] = '\0';
    string nombre(buffer);

    {
        lock_guard<mutex> lock(mtx);
        clientes.push_back({clientSocket, nombre, 0});
    }

    cout << nombre << " conectado\n";

    while (true) {
        bytes = recv(clientSocket, buffer, 1023, 0);

        if (bytes <= 0) {
            cout << nombre << " desconectado\n";
            break;
        }

        buffer[bytes] = '\0';
        string msg(buffer);

        if (msg.find("BUZZ") == 0) {
            lock_guard<mutex> lock(mtx);
            if (!buzzer_presionado) {
                buzzer_presionado = true;
                turno_actual = nombre;
                enviarATodos("TURN|" + nombre);
            }
        }

        if (msg.find("ANSWER|") == 0) {
            lock_guard<mutex> lock(mtx);

            if (nombre != turno_actual)
                continue;

            string respuesta = msg.substr(7);
            bool correcta = false;

            for (auto &p : preguntas) {
                if (p.second == respuesta) {
                    correcta = true;
                    break;
                }
            }

            if (correcta) {
                for (auto &c : clientes)
                    if (c.nombre == nombre)
                        c.puntos += 10;

                enviarATodos("RESULT|CORRECTA|" + nombre);
            } else {
                enviarATodos("RESULT|INCORRECTA|" + nombre);
            }

            for (auto &c : clientes) {
                enviarATodos("SCORE|" + c.nombre + "|" + to_string(c.puntos));
            }

            buzzer_presionado = false;
            turno_actual = "";
        }
    }

    closesocket(clientSocket);
}

void juego() {
    enviarATodos("START");

    int id = 1;

    for (auto &p : preguntas) {
        {
            lock_guard<mutex> lock(mtx);
            buzzer_presionado = false;
            turno_actual = "";
        }

        enviarATodos("QUESTION|" + to_string(id++) + "|" + p.first);

        Sleep(15000); // tiempo para responder

        enviarATodos("ROUND_END");
    }

    // ganador
    string ganador = "";
    int maxP = -1;

    for (auto &c : clientes) {
        if (c.puntos > maxP) {
            maxP = c.puntos;
            ganador = c.nombre;
        }
    }

    enviarATodos("END|" + ganador);
}

int main() {
    WSADATA wsa;
    WSAStartup(MAKEWORD(2, 2), &wsa);

    SOCKET servidor = socket(AF_INET, SOCK_STREAM, 0);

    sockaddr_in dir;
    dir.sin_family = AF_INET;
    dir.sin_port = htons(8080);
    dir.sin_addr.s_addr = INADDR_ANY;

    bind(servidor, (sockaddr*)&dir, sizeof(dir));
    listen(servidor, 5);

    cout << "Servidor iniciado...\n";

    int jugadores_minimos = 2;
    bool juego_iniciado = false;

    while (true) {
        SOCKET cliente = accept(servidor, nullptr, nullptr);
        thread(manejarCliente, cliente).detach();

        Sleep(500);

        if (!juego_iniciado && clientes.size() >= jugadores_minimos) {
            juego_iniciado = true;
            cout << "Iniciando juego...\n";
            thread(juego).detach();
        }
    }

    WSACleanup();
}