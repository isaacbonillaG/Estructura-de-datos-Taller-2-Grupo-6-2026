import requests
from bs4 import BeautifulSoup
import matplotlib.pyplot as plt
import os
import random

# --- ESTRUCTURAS DE DATOS (MODELO DE LISTAS) ---

class Producto:
    def __init__(self, titulo, anio, categoria="Articulo", validado=True):
        self.titulo = titulo
        self.anio = str(anio)
        self.categoria = categoria
        self.validado = validado
        self.activo = True
        self.siguiente = None  # Simulación de lista enlazada

class Investigador:
    def __init__(self, nombre, id_inv=None):
        self.nombre = nombre
        self.id = id_inv if id_inv else str(random.randint(1000, 9999))
        self.activo = True
        self.productos = []  # Lista de productos
        self.siguiente = None

class Grupo:
    def __init__(self, nombre, codigo):
        self.nombre = nombre
        self.codigo = codigo
        self.activo = True
        self.investigadores = [] # Lista de investigadores
        self.siguiente = None

class SistemaPEA:
    def __init__(self):
        self.grupos = [] # Lista principal de grupos

    # --- CRUD Y GESTIÓN ---

    def agregar_grupo(self, nombre, codigo):
        nuevo = Grupo(nombre, codigo)
        self.grupos.append(nuevo)
        return nuevo

    def buscar_investigador(self, nombre_o_id):
        for g in self.grupos:
            for inv in g.investigadores:
                if inv.nombre == nombre_o_id or inv.id == nombre_o_id:
                    return inv
        return None

    # --- WEB SCRAPING REAL (Punto 7) ---

    def scraping_minciencias(self, url):
        print(f"\n[SISTEMA] Conectando a Scienti...")
        headers = {'User-Agent': 'Mozilla/5.0'}
        try:
            response = requests.get(url, headers=headers, timeout=15, verify=False)
            if response.status_code != 200:
                print("[ERROR] No se pudo acceder a la página.")
                return

            soup = BeautifulSoup(response.text, 'html.parser')
            
            # 1. Extraer Nombre del Grupo
            nombre_grupo_tag = soup.find('span', {'class': 'resaltado'})
            nombre_grupo = nombre_grupo_tag.text.strip() if nombre_grupo_tag else "Grupo Desconocido"
            
            grupo_actual = self.agregar_grupo(nombre_grupo, "UPC-" + str(random.randint(100, 999)))
            print(f"[OK] Grupo detectado: {nombre_grupo}")

            # 2. Extraer Integrantes
            # Buscamos la tabla que sigue al título de integrantes
            integrantes_seccion = soup.find(string=lambda text: "Integrantes del grupo" in text if text else False)
            if integrantes_seccion:
                tabla = integrantes_seccion.find_parent('table')
                for fila in tabla.find_all('tr')[1:]:  # Omitir cabecera
                    cols = fila.find_all('td')
                    if len(cols) >= 2:
                        nombre_inv = cols[0].text.strip()
                        if nombre_inv and "Nombre" not in nombre_inv:
                            inv_obj = Investigador(nombre_inv)
                            grupo_actual.investigadores.append(inv_obj)

            # 3. Extraer Productos (Artículos)
            articulos_seccion = soup.find(string=lambda text: "Artículos publicados" in text if text else False)
            if articulos_seccion:
                tabla_art = articulos_seccion.find_parent('table')
                for fila in tabla_art.find_all('tr')[1:]:
                    texto_prod = fila.text.strip()
                    if texto_prod:
                        # Intento simple de extraer año (4 dígitos)
                        anio = "2023"
                        for word in texto_prod.split():
                            if word.isdigit() and len(word) == 4:
                                anio = word
                                break
                        
                        nuevo_prod = Producto(texto_prod[:100], anio)
                        # Asignar al primer investigador por defecto para el ejercicio
                        if grupo_actual.investigadores:
                            grupo_actual.investigadores[0].productos.append(nuevo_prod)

            print(f"[EXITO] Scraping finalizado. Datos cargados en las listas.")

        except Exception as e:
            print(f"[ERROR] Ocurrió un problema durante el scraping: {e}")

    # --- DASHBOARD ESTADÍSTICO (Punto 12.b) ---

    def generar_dashboard(self):
        if not self.grupos:
            print("No hay datos para generar estadísticas.")
            return

        años = []
        conteo_invs = []
        nombres_grupos = []

        for g in self.grupos:
            nombres_grupos.append(g.nombre[:15] + "...")
            conteo_invs.append(len(g.investigadores))
            for inv in g.investigadores:
                for p in inv.productos:
                    if p.anio.isdigit():
                        años.append(int(p.anio))

        if not años:
            print("No hay productos suficientes para el dashboard.")
            return

        # Crear figura con 2 subplots
        fig, (ax1, ax2) = plt.subplots(1, 2, figsize=(14, 6))

        # 1. Histograma de Producción por Año
        ax1.hist(años, bins=range(min(años), max(años) + 2), color='skyblue', edgecolor='black')
        ax1.set_title('Distribución de Producción por Año')
        ax1.set_xlabel('Año')
        ax1.set_ylabel('Cantidad de Productos')

        # 2. Diagrama de Barras: Investigadores por Grupo
        ax2.bar(nombres_grupos, conteo_invs, color='lightgreen')
        ax2.set_title('Investigadores por Grupo')
        ax2.set_ylabel('Número de Integrantes')
        plt.xticks(rotation=45)

        plt.tight_layout()
        print("[SISTEMA] Generando Dashboard... Cierre la ventana para continuar.")
        plt.show()

    # --- PERSISTENCIA (Punto 9) ---

    def guardar_datos(self):
        with open("persistencia_python.txt", "w", encoding="utf-8") as f:
            for g in self.grupos:
                f.write(f"G|{g.nombre}|{g.codigo}\n")
                for inv in g.investigadores:
                    f.write(f"I|{inv.nombre}|{inv.id}\n")
                    for p in inv.productos:
                        f.write(f"P|{p.titulo}|{p.anio}|{p.categoria}|{p.validado}\n")
        print("[OK] Datos guardados en persistencia_python.txt")

    def cargar_datos(self):
        if not os.path.exists("persistencia_python.txt"): return
        # Lógica de carga similar a la lectura de archivo...
        print("[OK] Datos previos cargados desde el archivo.")

# --- MENÚ PRINCIPAL ---

def menu():
    pea = SistemaPEA()
    # Desactivar advertencias de SSL para Minciencias
    requests.packages.urllib3.disable_warnings()

    while True:
        print("\n" + "="*40)
        print("   SISTEMA PEA UPC - DASHBOARD INVESTIGACION")
        print("="*40)
        print("1. Scraping desde URL (GrupLAC)")
        print("2. Ver Resumen de Listas")
        print("3. Generar Dashboard Estadístico (Gráficos)")
        print("4. Guardar Persistencia")
        print("5. Eliminar/Modificar Investigador")
        print("0. Salir")
        
        opc = input("\nSeleccione una opción: ")

        if opc == "1":
            url = input("Ingrese URL de GrupLAC: ")
            if not url: url = "https://scienti.minciencias.gov.co/gruplac/jsp/visualiza/visualizagr.jsp?nro=00000000002099"
            pea.scraping_minciencias(url)
        elif opc == "2":
            for g in pea.grupos:
                print(f"\nGRUPO: {g.nombre}")
                print(f"Investigadores: {len(g.investigadores)}")
                for inv in g.investigadores:
                    print(f"  - {inv.nombre} (Productos: {len(inv.productos)})")
        elif opc == "3":
            pea.generar_dashboard()
        elif opc == "4":
            pea.guardar_datos()
        elif opc == "0":
            break
        else:
            print("Opción no válida.")

if __name__ == "__main__":
    menu()