// =============================================================
// WattControl - Gestor inteligente de energia para una lavanderia
// EA3 - Una semana real con funciones, sobrecarga y matrices
// Precios supuestos con fines academicos; no son datos oficiales de XM.
// =============================================================
#include <iostream>
#include <iomanip>
#include <string>
#include <cctype>
#include <limits>

using namespace std;

// ---------------- Directivas y constantes ----------------
#define HORAS_DIA 24
#define DIAS_SEMANA 7
#define MAX_CARGAS 3

const float POTENCIA_ILUMINACION = 0.8f;
const float POTENCIA_SECADORA = 6.0f;
const float POTENCIA_LAVADORA = 4.0f;
const float POTENCIA_CONTRATADA = 9.0f;
const float PRECIO_CARO = 700.0f;
const float PRECIO_EMERGENCIA = 1500.0f;
const float NIVEL_ALERTA_EMBALSES = 40.0f;
const int PICO_INICIO = 18;
const int PICO_FIN = 20;
const int FALLA_CADA = 20;
const int HORAS_MINIMAS_SECADORA = 4;
const int HORAS_MINIMAS_LAVADORA = 6;
const float NIVEL_EMBALSES_REFERENCIA = 78.0f;

const string DIAS[DIAS_SEMANA] = {
    "Lunes", "Martes", "Miercoles", "Jueves",
    "Viernes", "Sabado", "Domingo"
};

// ---------------- Clase base abstracta ----------------
class Carga {
protected:
    string nombre;
    float potenciaKW;
    bool encendida;
    int horasUso;
    float energiaKWh;

public:
    Carga(string nombreCarga, float potencia)
        : nombre(nombreCarga), potenciaKW(potencia), encendida(false),
          horasUso(0), energiaKWh(0.0f) {}

    virtual ~Carga() {}
    virtual bool debeEncender(int hora, float precio, float nivelEmbalses) = 0;

    void encender() { encendida = true; }
    void apagar() { encendida = false; }

    void registrarHora() {
        if (encendida) {
            horasUso++;
            energiaKWh += potenciaKW;
        }
    }

    float costoHora(float precio) const {
        return encendida ? potenciaKW * precio : 0.0f;
    }

    void reiniciarEstadisticas() {
        horasUso = 0;
        energiaKWh = 0.0f;
        encendida = false;
    }

    string getNombre() const { return nombre; }
    float getPotencia() const { return potenciaKW; }
    bool estaEncendida() const { return encendida; }
    int getHorasUso() const { return horasUso; }
    float getEnergiaKWh() const { return energiaKWh; }
};

// ---------------- Herencia: carga critica ----------------
class CargaCritica : public Carga {
public:
    CargaCritica(string nombreCarga, float potencia)
        : Carga(nombreCarga, potencia) {}

    bool debeEncender(int hora, float precio, float nivelEmbalses) override {
        (void)hora;
        (void)precio;
        (void)nivelEmbalses;
        return true;
    }
};

// ---------------- Herencia: carga aplazable ----------------
class CargaAplazable : public Carga {
private:
    int horasMinimas;

public:
    CargaAplazable(string nombreCarga, float potencia, int minimoHoras)
        : Carga(nombreCarga, potencia), horasMinimas(minimoHoras) {}

    bool debeEncender(int hora, float precio, float nivelEmbalses) override {
        bool embalsesEnAlerta = nivelEmbalses < NIVEL_ALERTA_EMBALSES;
        bool horaPico = hora >= PICO_INICIO && hora <= PICO_FIN;
        bool energiaCara = precio > PRECIO_CARO;
        return !(embalsesEnAlerta || horaPico || energiaCara);
    }

    int getHorasMinimas() const { return horasMinimas; }
};

// ---------------- Composicion: medidor ----------------
class Medidor {
private:
    float energiaTotalKWh;
    float costoTotal;

public:
    Medidor() : energiaTotalKWh(0.0f), costoTotal(0.0f) {}

    void registrar(float potenciaEncendida, float precio) {
        energiaTotalKWh += potenciaEncendida;
        costoTotal += potenciaEncendida * precio;
    }

    void reiniciar() {
        energiaTotalKWh = 0.0f;
        costoTotal = 0.0f;
    }

    float getEnergiaTotal() const { return energiaTotalKWh; }
    float getCostoTotal() const { return costoTotal; }
};

// ---------------- Asociacion: mercado ----------------
class Mercado {
public:
    // Matriz de precios supuestos: filas = dias, columnas = horas.
    const float PRECIOS[DIAS_SEMANA][HORAS_DIA] = {
        {420,410,405,400,398,405,430,480,520,560,590,610,620,600,580,610,650,700,850,1100,1450,1200,850,600},
        {430,420,410,405,400,410,440,490,530,570,600,620,630,610,590,620,670,750,950,1250,1500,1300,900,620},
        {440,425,415,410,405,415,450,500,540,580,610,630,640,620,600,640,690,780,1000,1350,1580,1400,950,650},
        {435,420,415,405,400,410,445,495,535,575,605,625,635,615,595,635,680,760,980,1300,1550,1350,920,630},
        {450,440,430,420,415,425,460,510,550,590,620,640,650,630,610,660,720,850,1100,1450,1612,1500,1000,680},
        {460,450,440,430,425,435,470,520,560,600,630,650,660,640,620,680,750,900,1150,1500,1600,1450,1050,700},
        {425,415,405,400,398,405,430,470,500,530,550,570,580,560,540,570,600,650,750,950,1200,1000,750,550}
    };

    float precio(int dia, int hora) const {
        if (dia < 0 || dia >= DIAS_SEMANA || hora < 0 || hora >= HORAS_DIA)
            return 0.0f;
        return PRECIOS[dia][hora];
    }

    float nivelEmbalses(float lecturaEscenario) const {
        return lecturaEscenario;
    }
};

// ---------------- Agregacion: negocio contiene referencias a cargas ----------------
class Negocio {
private:
    string nombre;
    string responsable;
    Carga* cargas[MAX_CARGAS];
    int cantidadCargas;
    Medidor medidor;
    Mercado* mercado;

    float costos[DIAS_SEMANA][HORAS_DIA];
    float costosDiarios[DIAS_SEMANA];
    int horasPorDia[DIAS_SEMANA][MAX_CARGAS];

    float costoSinGestor;
    int horasSimuladas;
    int fallasLectura;
    bool huboSimulacion;
    bool emergenciaRacionamiento;
    bool alertaPotencia;
    float nivelEmbalsesUsado;

    float potenciaEncendida() const {
        float total = 0.0f;
        for (int i = 0; i < cantidadCargas; i++)
            if (cargas[i]->estaEncendida()) total += cargas[i]->getPotencia();
        return total;
    }

    void aplicarLimitePotencia() {
        if (potenciaEncendida() > POTENCIA_CONTRATADA) {
            int indiceMayor = -1;
            float mayorPotencia = -1.0f;

            for (int i = 0; i < cantidadCargas; i++) {
                CargaAplazable* aplazable = dynamic_cast<CargaAplazable*>(cargas[i]);
                if (aplazable != nullptr && cargas[i]->estaEncendida() &&
                    cargas[i]->getPotencia() > mayorPotencia) {
                    mayorPotencia = cargas[i]->getPotencia();
                    indiceMayor = i;
                }
            }

            if (indiceMayor != -1) {
                cargas[indiceMayor]->apagar();
                alertaPotencia = true;
            }
        }
    }

    void registrarHorasDelDia(int dia) {
        for (int i = 0; i < cantidadCargas; i++) {
            if (cargas[i]->estaEncendida()) horasPorDia[dia][i]++;
            cargas[i]->registrarHora();
        }
    }

    // Prioriza las horas minimas de la secadora sin exceder la potencia.
    void priorizarMinimoSecadora(int dia, int hora, float precioActual) {
        if (hora >= PICO_INICIO && hora <= PICO_FIN) return;
        if (precioActual > PRECIO_CARO ||
            nivelEmbalsesUsado < NIVEL_ALERTA_EMBALSES) return;

        for (int i = 0; i < cantidadCargas; i++) {
            CargaAplazable* secadora = dynamic_cast<CargaAplazable*>(cargas[i]);
            if (secadora != nullptr &&
                cargas[i]->getNombre() == "Secadora" &&
                horasPorDia[dia][i] < secadora->getHorasMinimas()) {
                for (int j = 0; j < cantidadCargas; j++) {
                    if (cargas[j]->getNombre() == "Lavadora industrial")
                        cargas[j]->apagar();
                }
                cargas[i]->encender();
                break;
            }
        }
    }

public:
    Negocio(string nombreNegocio, string nombreResponsable, Mercado* mercadoExterno)
        : nombre(nombreNegocio), responsable(nombreResponsable),
          cantidadCargas(0), mercado(mercadoExterno), costoSinGestor(0.0f),
          horasSimuladas(0), fallasLectura(0), huboSimulacion(false),
          emergenciaRacionamiento(false), alertaPotencia(false),
          nivelEmbalsesUsado(NIVEL_EMBALSES_REFERENCIA) {
        for (int i = 0; i < MAX_CARGAS; i++) cargas[i] = nullptr;
        for (int d = 0; d < DIAS_SEMANA; d++) {
            costosDiarios[d] = 0.0f;
            for (int h = 0; h < HORAS_DIA; h++) costos[d][h] = 0.0f;
            for (int c = 0; c < MAX_CARGAS; c++) horasPorDia[d][c] = 0;
        }
    }

    void agregarCarga(Carga* carga) {
        if (cantidadCargas < MAX_CARGAS) cargas[cantidadCargas++] = carga;
        else cout << "No hay espacio para agregar otra carga.\n";
    }

    void mostrarCargas() const {
        cout << "\nNEGOCIO: " << nombre << " | Responsable: " << responsable << "\n";
        cout << "Potencia contratada: " << POTENCIA_CONTRATADA << " kW\n";
        cout << left << setw(25) << "Carga" << setw(15) << "Tipo" << "Potencia\n";
        cout << string(52, '-') << "\n";
        for (int i = 0; i < cantidadCargas; i++) {
            string tipo = dynamic_cast<CargaCritica*>(cargas[i]) != nullptr
                              ? "Critica" : "Aplazable";
            cout << left << setw(25) << cargas[i]->getNombre()
                 << setw(15) << tipo << cargas[i]->getPotencia() << " kW\n";
        }
        cout << right;
    }

    void evaluar(int hora, float precioActual, float nivel) {
        cout << "\nEvaluacion para las " << hora << ":00 | Precio: $"
             << fixed << setprecision(0) << precioActual
             << " COP/kWh | Embalses: " << nivel << "%\n";
        if (nivel < NIVEL_ALERTA_EMBALSES)
            cout << "ALERTA: Riesgo de racionamiento. Solo funciona la carga critica.\n";

        for (int i = 0; i < cantidadCargas; i++) {
            if (cargas[i]->debeEncender(hora, precioActual, nivel))
                cargas[i]->encender();
            else
                cargas[i]->apagar();
        }
        aplicarLimitePotencia();

        for (int i = 0; i < cantidadCargas; i++)
            cout << "  " << left << setw(25) << cargas[i]->getNombre()
                 << (cargas[i]->estaEncendida() ? "ENCENDER" : "APLAZAR/APAGAR") << "\n";
        cout << right;
    }

    // Sobrecarga 1: costo de una carga durante una hora.
    float costo(float kW, float precioActual) const {
        return kW * precioActual;
    }

    // Sobrecarga 2: suma los elementos de un arreglo de costos.
    float costo(const float valores[], int n) const {
        float total = 0.0f;
        for (int i = 0; i < n; i++) total += valores[i];
        return total;
    }

    float promedio(const float valores[], int n) const {
        if (n <= 0) return 0.0f;
        return costo(valores, n) / n;
    }

    float costoSemana() const {
        return costo(costosDiarios, DIAS_SEMANA);
    }

    int diaMasCaro() const {
        int indice = 0;
        for (int d = 1; d < DIAS_SEMANA; d++)
            if (costosDiarios[d] > costosDiarios[indice]) indice = d;
        return indice;
    }

    void horaMasCara(int& diaMayor, int& horaMayor) const {
        diaMayor = 0;
        horaMayor = 0;
        float mayor = mercado->precio(0, 0);
        for (int d = 0; d < DIAS_SEMANA; d++) {
            for (int h = 0; h < HORAS_DIA; h++) {
                if (mercado->precio(d, h) > mayor) {
                    mayor = mercado->precio(d, h);
                    diaMayor = d;
                    horaMayor = h;
                }
            }
        }
    }

    void simularSemana(float nivelInicialEmbalses) {
        medidor.reiniciar();
        costoSinGestor = 0.0f;
        horasSimuladas = 0;
        fallasLectura = 0;
        emergenciaRacionamiento = false;
        alertaPotencia = false;
        huboSimulacion = true;
        nivelEmbalsesUsado = mercado->nivelEmbalses(nivelInicialEmbalses);

        for (int i = 0; i < cantidadCargas; i++) cargas[i]->reiniciarEstadisticas();
        for (int d = 0; d < DIAS_SEMANA; d++) {
            costosDiarios[d] = 0.0f;
            for (int h = 0; h < HORAS_DIA; h++) costos[d][h] = 0.0f;
            for (int c = 0; c < MAX_CARGAS; c++) horasPorDia[d][c] = 0;
        }

        cout << "\nSIMULACION SEMANAL - " << nombre << "\n";
        cout << "Responsable: " << responsable
             << " | Embalses: " << nivelEmbalsesUsado << "%\n";
        cout << "Precios supuestos para el ejercicio; no corresponden a datos oficiales XM.\n";

        for (int dia = 0; dia < DIAS_SEMANA && !emergenciaRacionamiento; dia++) {
            cout << "\n========== " << DIAS[dia] << " ==========\n";
            cout << left << setw(6) << "Hora" << setw(10) << "Precio"
                 << setw(12) << "Embalses" << setw(14) << "Ilum./caja"
                 << setw(14) << "Secadora" << setw(14) << "Lavadora"
                 << "Costo hora\n";

            for (int hora = 0; hora < HORAS_DIA; hora++) {
                float precioActual = mercado->precio(dia, hora);
                float costoSinGestorHora = costo(
                    POTENCIA_ILUMINACION + POTENCIA_SECADORA + POTENCIA_LAVADORA,
                    precioActual);
                costoSinGestor += costoSinGestorHora;
                horasSimuladas++;

                if (precioActual > PRECIO_EMERGENCIA &&
                    nivelEmbalsesUsado < NIVEL_ALERTA_EMBALSES) {
                    for (int i = 0; i < cantidadCargas; i++) {
                        if (dynamic_cast<CargaCritica*>(cargas[i]) != nullptr)
                            cargas[i]->encender();
                        else
                            cargas[i]->apagar();
                    }
                    registrarHorasDelDia(dia);
                    float potenciaHora = potenciaEncendida();
                    float costoHora = costo(potenciaHora, precioActual);
                    medidor.registrar(potenciaHora, precioActual);
                    costos[dia][hora] = costoHora;
                    costosDiarios[dia] += costoHora;
                    emergenciaRacionamiento = true;
                    cout << setw(6) << hora << setw(10) << precioActual
                         << setw(12) << nivelEmbalsesUsado
                         << setw(14) << "ON" << setw(14) << "OFF"
                         << setw(14) << "OFF" << "$" << fixed
                         << setprecision(0) << costoHora
                         << " EMERGENCIA: finaliza la semana.\n";
                    break;
                }

                bool falla = (horasSimuladas % FALLA_CADA == 0);
                if (falla) {
                    fallasLectura++;
                    for (int i = 0; i < cantidadCargas; i++) {
                        if (dynamic_cast<CargaCritica*>(cargas[i]) != nullptr)
                            cargas[i]->encender();
                        else
                            cargas[i]->apagar();
                    }
                } else {
                    for (int i = 0; i < cantidadCargas; i++) {
                        if (cargas[i]->debeEncender(hora, precioActual, nivelEmbalsesUsado))
                            cargas[i]->encender();
                        else
                            cargas[i]->apagar();
                    }
                    priorizarMinimoSecadora(dia, hora, precioActual);
                    aplicarLimitePotencia();
                }

                float potenciaHora = potenciaEncendida();
                float costoHora = 0.0f;
                for (int i = 0; i < cantidadCargas; i++) {
                    if (cargas[i]->estaEncendida())
                        costoHora += cargas[i]->costoHora(precioActual);
                }
                registrarHorasDelDia(dia);
                medidor.registrar(potenciaHora, precioActual);
                costos[dia][hora] = costoHora;
                costosDiarios[dia] += costoHora;

                cout << setw(6) << hora << setw(10) << precioActual
                     << setw(12) << nivelEmbalsesUsado;
                for (int i = 0; i < cantidadCargas; i++)
                    cout << setw(14) << (cargas[i]->estaEncendida() ? "ON" : "OFF");
                cout << "$" << fixed << setprecision(0) << costoHora;
                if (falla) cout << " (falla: solo critica)";
                cout << "\n";
            }
        }

        cout << "\nSimulacion semanal finalizada. Consulte el reporte semanal.\n";
    }

    void resumen() const {
        if (!huboSimulacion) {
            cout << "Todavia no se ha realizado una simulacion semanal.\n";
            return;
        }

        cout << "\n========== REPORTE SEMANAL WATTCONTROL ==========\n";
        cout << "Negocio: " << nombre << "\nResponsable: " << responsable << "\n\n";
        cout << left << setw(16) << "Dia" << "Costo con gestor\n";
        cout << string(34, '-') << "\n";
        for (int d = 0; d < DIAS_SEMANA; d++)
            cout << left << setw(16) << DIAS[d] << "$"
                 << fixed << setprecision(0) << costosDiarios[d] << " COP\n";

        int diaCaro = diaMasCaro();
        int diaHoraCaro, horaCaro;
        horaMasCara(diaHoraCaro, horaCaro);

        float costoCon = costoSemana();
        float costoSemanaSinGestor = costoSinGestor;
        float ahorro = costoSemanaSinGestor - costoCon;
        float porcentajeAhorro = costoSemanaSinGestor > 0.0f
            ? (ahorro / costoSemanaSinGestor) * 100.0f : 0.0f;

        cout << "\nDia mas costoso: " << DIAS[diaCaro] << "\n";
        cout << "Hora con precio mas alto: " << DIAS[diaHoraCaro]
             << " a las " << horaCaro << ":00 ($"
             << mercado->precio(diaHoraCaro, horaCaro) << " COP/kWh)\n";
        cout << "Horas procesadas: " << horasSimuladas << " de 168\n";
        cout << "Fallas de lectura: " << fallasLectura << "\n";
        cout << "Energia con gestor: " << medidor.getEnergiaTotal() << " kWh\n";
        cout << "Costo semanal con gestor: $" << costoCon << " COP\n";
        cout << "Costo semanal sin gestor: $" << costoSemanaSinGestor << " COP\n";
        cout << "Ahorro semanal: $" << ahorro << " COP ("
             << setprecision(1) << porcentajeAhorro << "%)\n";
        cout << "Ahorro mensual estimado (x4): $" << ahorro * 4.0f << " COP\n";
        cout << "Costo mensual estimado con gestor (x4): $" << costoCon * 4.0f << " COP\n";
        cout << "Promedio diario con gestor: $" << promedio(costosDiarios, DIAS_SEMANA) << " COP\n\n";

        cout << "Cumplimiento de horas minimas por dia:\n";
        for (int d = 0; d < DIAS_SEMANA; d++) {
            cout << "  " << DIAS[d] << ": ";
            for (int i = 0; i < cantidadCargas; i++) {
                CargaAplazable* aplazable = dynamic_cast<CargaAplazable*>(cargas[i]);
                if (aplazable != nullptr) {
                    cout << cargas[i]->getNombre() << " "
                         << horasPorDia[d][i] << "/"
                         << aplazable->getHorasMinimas() << " h; ";
                }
            }
            cout << "\n";
        }

        int diasCumplidos = 0;
        for (int d = 0; d < DIAS_SEMANA; d++) {
            bool cumpleDia = true;
            for (int i = 0; i < cantidadCargas; i++) {
                CargaAplazable* aplazable = dynamic_cast<CargaAplazable*>(cargas[i]);
                if (aplazable != nullptr &&
                    horasPorDia[d][i] < aplazable->getHorasMinimas())
                    cumpleDia = false;
            }
            if (cumpleDia) diasCumplidos++;
        }
        cout << "Dias en que todas las cargas aplazables cumplieron el minimo: "
             << diasCumplidos << " de 7\n";
        if (emergenciaRacionamiento)
            cout << "La simulacion se detuvo por emergencia de racionamiento.\n";
        if (alertaPotencia)
            cout << "Se activo la proteccion por potencia contratada.\n";
        cout << "=================================================\n";
    }
};

// ---------------- Validaciones ----------------
int leerEnteroRango(const string& mensaje, int minimo, int maximo) {
    int valor;
    do {
        cout << mensaje;
        cin >> valor;
        if (cin.fail()) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "Entrada invalida. Ingrese un numero entero.\n";
            valor = minimo - 1;
        } else if (valor < minimo || valor > maximo) {
            cout << "Valor fuera del rango permitido.\n";
        }
    } while (valor < minimo || valor > maximo);
    return valor;
}

string leerTextoValido(const string& mensaje) {
    string texto;
    bool valido = false;
    do {
        cout << mensaje;
        getline(cin, texto);

        if (texto.empty()) {
            cout << "El texto no puede estar vacio.\n";
        } else if (texto.length() < 3) {
            cout << "Debe contener minimo 3 caracteres.\n";
        } else if (!isupper(static_cast<unsigned char>(texto.at(0)))) {
            cout << "La primera letra debe estar en mayuscula.\n";
        } else {
            valido = true;
        }
    } while (!valido);
    return texto;
}

// ---------------- Programa principal ----------------
int main() {
    cout << "==============================================\n";
    cout << "       WATTCONTROL - LAVANDERIA EA3\n";
    cout << "==============================================\n";

    string nombreNegocio = leerTextoValido("Nombre del negocio (inicie con mayuscula): ");
    string responsable = leerTextoValido("Nombre del responsable (inicie con mayuscula): ");

    Mercado mercado;
    CargaCritica iluminacionCaja("Iluminacion y caja", POTENCIA_ILUMINACION);
    CargaAplazable secadora("Secadora", POTENCIA_SECADORA, HORAS_MINIMAS_SECADORA);
    CargaAplazable lavadora("Lavadora industrial", POTENCIA_LAVADORA, HORAS_MINIMAS_LAVADORA);

    Negocio lavanderia(nombreNegocio, responsable, &mercado);
    lavanderia.agregarCarga(&iluminacionCaja);
    lavanderia.agregarCarga(&secadora);
    lavanderia.agregarCarga(&lavadora);

    lavanderia.mostrarCargas();

    int opcion;
    do {
        cout << "\n--------------- MENU PRINCIPAL ---------------\n";
        cout << "1. Evaluar decision manual de las cargas\n";
        cout << "2. Simular la semana completa (7 dias / 168 horas)\n";
        cout << "3. Ver reporte semanal\n";
        cout << "0. Salir\n";
        opcion = leerEnteroRango("Seleccione una opcion: ", 0, 3);

        switch (opcion) {
            case 1: {
                int hora = leerEnteroRango("Ingrese la hora (0 a 23): ", 0, 23);
                float precioManual;
                cout << "Ingrese el precio COP/kWh: ";
                cin >> precioManual;
                while (cin.fail() || precioManual <= 0.0f) {
                    cin.clear();
                    cin.ignore(numeric_limits<streamsize>::max(), '\n');
                    cout << "Precio invalido. Ingrese un valor mayor que cero: ";
                    cin >> precioManual;
                }
                int embalses = leerEnteroRango("Ingrese nivel de embalses (0 a 100 %): ", 0, 100);
                lavanderia.evaluar(hora, precioManual, static_cast<float>(embalses));
                break;
            }
            case 2: {
                int nivel = leerEnteroRango(
                    "Nivel de embalses para la semana (0 a 100 %): ", 0, 100);
                lavanderia.simularSemana(static_cast<float>(nivel));
                break;
            }
            case 3:
                lavanderia.resumen();
                break;
            case 0:
                cout << "Gracias por utilizar WattControl. Hasta pronto.\n";
                break;
        }
    } while (opcion != 0);

    return 0;
}
