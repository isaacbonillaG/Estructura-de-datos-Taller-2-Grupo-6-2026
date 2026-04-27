#include <iostream>
#include <string>
#include <fstream>
#include <vector>
#include <cstdlib>
#include <algorithm>

using namespace std;

// --- ESTRUCTURAS DE DATOS (LISTAS ENLAZADAS) ---

struct Producto {
    string titulo;
    string anio;
    bool activo;
    Producto* siguiente;

    Producto(string t, string a) : titulo(t), anio(a), activo(true), siguiente(nullptr) {}
};

struct Investigador {
    string nombre;
    bool activo;
    Producto* listaProductos;
    Investigador* siguiente;

    Investigador(string n) : nombre(n), activo(true), listaProductos(nullptr), siguiente(nullptr) {}
};

struct Grupo {
    string nombre;
    string codigo;
    bool activo;
    Investigador* listaInvestigadores;
    Grupo* siguiente;

    Grupo(string n, string c) : nombre(n), codigo(c), activo(true), listaInvestigadores(nullptr), siguiente(nullptr) {}
};

class SistemaPEA {
private:
    Grupo* cabeza;

    // Limpiador avanzado: elimina etiquetas, espacios y entidades HTML
    string limpiarTotalmente(string texto) {
        string refactor = "";
        bool enEtiqueta = false;
        for (size_t i = 0; i < texto.length(); i++) {
            if (texto[i] == '<') enEtiqueta = true;
            else if (texto[i] == '>') enEtiqueta = false;
            else if (!enEtiqueta) {
                // Filtramos caracteres basura y entidades comunes
                if (texto[i] >= 32 && texto[i] <= 126) refactor += texto[i];
            }
        }
        // Limpiar entidades &nbsp; y similares
        size_t pos;
        while ((pos = refactor.find("&nbsp;")) != string::npos) refactor.erase(pos, 6);
        while ((pos = refactor.find("&amp;")) != string::npos) refactor.erase(pos, 5);
        
        // Trim (eliminar espacios inicio/fin)
        size_t first = refactor.find_first_not_of(' ');
        if (string::npos == first) return "";
        size_t last = refactor.find_last_not_of(' ');
        return refactor.substr(first, (last - first + 1));
    }

public:
    SistemaPEA() : cabeza(nullptr) {}

    // --- MÉTODOS DE GESTIÓN DE LISTAS ---

    void insertarGrupo(string n, string c) {
        Grupo* nuevo = new Grupo(n, c);
        nuevo->siguiente = cabeza;
        cabeza = nuevo;
    }

    void insertarInvestigador(string n) {
        if (!cabeza) {
            // Si no hay grupo, creamos uno genérico para no perder la info
            insertarGrupo("Grupo Importado Automatico", "SC-TEMP");
        }
        Investigador* nuevo = new Investigador(n);
        nuevo->siguiente = cabeza->listaInvestigadores;
        cabeza->listaInvestigadores = nuevo;
    }

    void insertarProducto(string t, string a) {
        if (!cabeza || !cabeza->listaInvestigadores) return;
        Producto* nuevo = new Producto(t, a);
        // Se asocia al último investigador insertado
        nuevo->siguiente = cabeza->listaInvestigadores->listaProductos;
        cabeza->listaInvestigadores->listaProductos = nuevo;
    }

    // --- MOTOR DE SCRAPING CON VERIFICACIÓN ---

    void procesarURL(string url) {
        cout << "\n[1/3] Conectando con Minciencias (GrupLAC)..." << endl;
        
        // Usamos curl con -L (follow redirects) y -k (insecure para evitar líos de certificados)
        string comando = "curl -L -k -s -o raw_data.html \"" + url + "\"";
        system(comando.c_str());

        ifstream archivo("raw_data.html");
        if (!archivo.is_open()) {
            cout << "[ERROR] No se pudo crear el archivo temporal de datos." << endl;
            return;
        }

        cout << "[2/3] Analizando estructura de la pagina..." << endl;
        string linea;
        int seccion = 0; // 1: Integrantes, 2: Productos
        int creados = 0;

        while (getline(archivo, linea)) {
            // Detección de Nombre de Grupo
            if (linea.find("resaltado") != string::npos && cabeza == nullptr) {
                string nombreG = limpiarTotalmente(linea);
                if (nombreG.length() > 3) {
                    insertarGrupo(nombreG, "001");
                    cout << "[LISTA] Nodo Grupo creado: " << nombreG << endl;
                }
            }

            // Detección de Secciones
            if (linea.find("Integrantes del grupo") != string::npos) seccion = 1;
            if (linea.find("Art&iacute;culos publicados") != string::npos) seccion = 2;

            // Scraping de Integrantes
            if (seccion == 1 && linea.find("generarCurriculoCv.do") != string::npos) {
                string nombreInv = limpiarTotalmente(linea);
                if (nombreInv.length() > 5) {
                    insertarInvestigador(nombreInv);
                    creados++;
                }
            }

            // Scraping de Productos (Busca el patrón de la tabla de artículos)
            if (seccion == 2 && linea.find("<td>") != string::npos && (linea.find(".-") != string::npos || linea.find(".&nbsp;") != string::npos)) {
                string tituloP = limpiarTotalmente(linea);
                if (tituloP.length() > 15) {
                    insertarProducto(tituloP, "2024");
                    creados++;
                }
            }
        }

        archivo.close();
        if (creados > 0) {
            cout << "[3/3] ¡Exito! Se han poblado las listas con los datos de la URL." << endl;
        } else {
            cout << "[ERROR] Las listas siguen vacias. Esto puede ser por bloqueo de Minciencias o URL incorrecta." << endl;
        }
    }

    void imprimirReporte() {
        cout << "\n==================================================";
        cout << "\n       REPORTE ACTUAL DE ESTRUCTURAS PEA";
        cout << "\n==================================================";

        if (!cabeza) {
            cout << "\n[!] LISTAS VACIAS: No hay datos en memoria dinámica.";
            return;
        }

        Grupo* g = cabeza;
        while (g) {
            cout << "\n\nGRUPO: " << g->nombre << " (Cod: " << g->codigo << ")";
            
            Investigador* i = g->listaInvestigadores;
            if (!i) cout << "\n  |_ (Sin investigadores en lista)";
            while (i) {
                cout << "\n  |_ INVESTIGADOR: " << i->nombre;
                
                Producto* p = i->listaProductos;
                if (!p) cout << "\n     |_ (Sin productos asociados)";
                while (p) {
                    cout << "\n     > PRODUCTO: " << p->titulo.substr(0, 60) << "...";
                    p = p->siguiente;
                }
                i = i->siguiente;
            }
            g = g->siguiente;
        }
        cout << "\n\n==================================================\n";
    }

    void guardarTxt() {
        ofstream f("persistencia_pea_upc.txt");
        Grupo* g = cabeza;
        while (g) {
            f << "G|" << g->nombre << "|" << g->codigo << "\n";
            Investigador* i = g->listaInvestigadores;
            while (i) {
                f << "I|" << i->nombre << "\n";
                Producto* p = i->listaProductos;
                while (p) {
                    f << "P|" << p->titulo << "|" << p->anio << "\n";
                    p = p->siguiente;
                }
                i = i->siguiente;
            }
            g = g->siguiente;
        }
        f.close();
        cout << "[OK] Persistencia guardada en 'persistencia_pea_upc.txt'" << endl;
    }

    void menu() {
        int opc;
        string url;
        do {
            cout << "\n--- PEA UPC: GESTION DE INVESTIGACION ---";
            cout << "\n1. Extraer Datos desde URL (Web Scraping)";
            cout << "\n2. Ver Estructura de Listas (Memoria)";
            cout << "\n3. Guardar Persistencia (Archivo TXT)";
            cout << "\n0. Salir";
            cout << "\nSeleccione: "; cin >> opc;

            switch (opc) {
                case 1:
                    cout << "Ingrese la URL de Scienti: "; cin >> url;
                    procesarURL(url);
                    break;
                case 2:
                    imprimirReporte();
                    break;
                case 3:
                    guardarTxt();
                    break;
            }
        } while (opc != 0);
    }
};

int main() {
    SistemaPEA pea;
    pea.menu();
    return 0;
}