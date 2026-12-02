#include <algorithm>
#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>
using namespace std;

enum class TipoCuenta { AHORRO, JOVEN, PLUS, EMPRESARIAL, TARJETA_CREDITO };

string nombreTipo(TipoCuenta t) {
    switch (t) {
        case TipoCuenta::AHORRO:      return "Ahorro";
        case TipoCuenta::JOVEN:       return "Joven";
        case TipoCuenta::PLUS:        return "Plus";
        case TipoCuenta::EMPRESARIAL: return "Empresarial";
        default:                      return "Tarjeta de credito";
    }
}


// SINGLETON 1: Tarifario. 

class Tarifario {
    struct Rango { double min, max; };
    map<string, Rango> tasas;

    Tarifario() {  // privado
        tasas["Prestamo personal"]      = {8.0, 10.0};
        tasas["Transferencia nacional"] = {0.5, 4.0};
        tasas["Compra con tarjeta"]     = {15.0, 25.0};
    }
public:
    Tarifario(const Tarifario&) = delete;       
    Tarifario& operator=(const Tarifario&) = delete;

    static Tarifario& getInstancia() {
        static Tarifario unica; 
        return unica;
    }

    // consentimiento del cliente
    bool registrar(const string& op, double min, double max, bool consentimiento) {
        if (!consentimiento || min > max) return false;
        tasas[op] = {min, max};
        return true;
    }

    double tasa(const string& op, double calificacion) const {
        const Rango& r = tasas.at(op);
        calificacion = max(0.0, min(100.0, calificacion));
        return r.max - (r.max - r.min) * calificacion / 100.0;
    }
};

struct Movimiento {
    string fecha;      
    string detalle;
    double tasa;       
    double dSaldo;    
    double dDeuda;    
};

class Cuenta {
    string id;
    TipoCuenta tipo;
    vector<string> titulares;   
    vector<Movimiento> movs;
public:
    Cuenta(string id, TipoCuenta tipo, vector<string> titulares)
        : id(move(id)), tipo(tipo), titulares(move(titulares)) {}

    const string& getId() const { return id; }
    TipoCuenta getTipo() const { return tipo; }
    bool esMancomunada() const { return titulares.size() > 1; }

    double saldo(const string& corte = "9999-12-31") const {
        double s = 0;
        for (const auto& m : movs) if (m.fecha <= corte) s += m.dSaldo;
        return s;
    }
    double deuda(const string& corte = "9999-12-31") const {
        double d = 0;
        for (const auto& m : movs) if (m.fecha <= corte) d += m.dDeuda;
        return d;
    }

    void depositar(const string& f, double monto) {
        movs.push_back({f, "Deposito", 0, monto, 0});
    }

    bool pedirPrestamo(const string& f, double monto, double calif) {
        if (tipo == TipoCuenta::TARJETA_CREDITO) return false;
        double t = Tarifario::getInstancia().tasa("Prestamo personal", calif);
        movs.push_back({f, "Prestamo personal", t, monto, monto * (1 + t / 100)});
        return true;
    }

    bool comprarConTarjeta(const string& f, double monto, double calif, const string& det) {
        if (tipo != TipoCuenta::TARJETA_CREDITO) return false;
        double t = Tarifario::getInstancia().tasa("Compra con tarjeta", calif);
        movs.push_back({f, "Compra: " + det, t, 0, monto * (1 + t / 100)});
        return true;
    }

    // La comision de la transferencia la paga quien envia
    bool transferir(const string& f, Cuenta& destino, double monto, double calif) {
        if (tipo == TipoCuenta::TARJETA_CREDITO) return false;
        double t = Tarifario::getInstancia().tasa("Transferencia nacional", calif);
        double total = monto + monto * t / 100;
        if (saldo() < total) return false;
        movs.push_back({f, "Transferencia a " + destino.id, t, -total, 0});
        destino.movs.push_back({f, "Transferencia de " + id, 0, monto, 0});
        return true;
    }

    // Pago parcial 
    bool pagarDeuda(const string& f, double monto, Cuenta& origen) {
        if (monto <= 0 || monto > deuda() || origen.saldo() < monto) return false;
        origen.movs.push_back({f, "Pago de deuda de " + id, 0, -monto, 0});
        movs.push_back({f, "Abono a deuda", 0, 0, -monto});
        return true;
    }
    bool liquidar(const string& f, Cuenta& origen) { return pagarDeuda(f, deuda(), origen); }

    void imprimir(const string& corte) const {
        cout << "[" << id << "] " << nombreTipo(tipo);
        if (esMancomunada()) {
            cout << " mancomunada (";
            for (size_t i = 0; i < titulares.size(); ++i) cout << (i ? ", " : "") << titulares[i];
            cout << ")";
        }
        cout << "\n";
        for (const auto& m : movs) {
            if (m.fecha > corte) continue;
            cout << "   " << m.fecha << "  " << left << setw(28) << m.detalle << right
                 << " tasa " << setw(5) << m.tasa << "%  saldo " << setw(9) << m.dSaldo
                 << "  deuda " << setw(9) << m.dDeuda << "\n";
        }
        cout << "   -> saldo al corte: " << saldo(corte) << " | deuda al corte: " << deuda(corte) << "\n";
    }
};

// SINGLETON 2 (por cliente): 

class RepositorioCuentas {
    string cliente;
    double calificacion = 50;
    vector<shared_ptr<Cuenta>> cuentas;  

    explicit RepositorioCuentas(string c) : cliente(move(c)) {}  // privado

    static map<string, unique_ptr<RepositorioCuentas>>& registro() {
        static map<string, unique_ptr<RepositorioCuentas>> r;
        return r;
    }
    static string nuevoId() { static int n = 100; return "CTA-" + to_string(++n); }
public:
    RepositorioCuentas(const RepositorioCuentas&) = delete;
    RepositorioCuentas& operator=(const RepositorioCuentas&) = delete;

    // Punto de acceso: si el cliente ya tiene repositorio lo devuelve, si no lo crea
    static RepositorioCuentas& de(const string& cliente) {
        auto& reg = registro();
        auto it = reg.find(cliente);
        if (it == reg.end())
            it = reg.emplace(cliente, unique_ptr<RepositorioCuentas>(new RepositorioCuentas(cliente))).first;
        return *it->second;
    }

    void setCalificacion(double c) { calificacion = c; }
    double getCalificacion() const { return calificacion; }

    shared_ptr<Cuenta> abrirCuenta(TipoCuenta t) {
        auto c = make_shared<Cuenta>(nuevoId(), t, vector<string>{cliente});
        cuentas.push_back(c);
        return c;
    }
    // Una sola Cuenta registrada en el repositorio de cada titular
    static shared_ptr<Cuenta> abrirMancomunada(TipoCuenta t, const vector<string>& titulares) {
        auto c = make_shared<Cuenta>(nuevoId(), t, titulares);
        for (const auto& nombre : titulares) de(nombre).cuentas.push_back(c);
        return c;
    }

    // Estado global 
    void estadoDeCuenta(const string& corte, optional<TipoCuenta> tipo = nullopt) const {
        cout << "\n=== Estado de cuenta de " << cliente << " al " << corte
             << (tipo ? string(" (solo ") + nombreTipo(*tipo) + ")" : string(" (global)")) << " ===\n";
        double sTotal = 0, dTotal = 0;
        for (const auto& c : cuentas) {
            if (tipo && c->getTipo() != *tipo) continue;
            c->imprimir(corte);
            sTotal += c->saldo(corte);
            dTotal += c->deuda(corte);
        }
        cout << "TOTAL -> saldo: " << sTotal << " | deuda: " << dTotal << "\n";
    }
};

int main() {
    cout << fixed << setprecision(2);

    // 1. Verificacion de los Singleton
    auto& t1 = Tarifario::getInstancia();
    auto& t2 = Tarifario::getInstancia();
    auto& valeria = RepositorioCuentas::de("Valeria");
    auto& valeria2 = RepositorioCuentas::de("Valeria");
    auto& diego = RepositorioCuentas::de("Diego");
    cout << "Tarifario: misma instancia? " << (&t1 == &t2 ? "SI" : "NO") << "\n";
    cout << "Repositorio Valeria vs Valeria: " << (&valeria == &valeria2 ? "misma" : "distinta")
         << " | Valeria vs Diego: " << (&valeria == &diego ? "misma" : "distinta") << "\n";

    valeria.setCalificacion(85);
    diego.setCalificacion(40);

    // 2. Apertura de cuentas 
    auto ahorroValeria = valeria.abrirCuenta(TipoCuenta::AHORRO);
    auto tcValeria     = valeria.abrirCuenta(TipoCuenta::TARJETA_CREDITO);
    auto empDiego      = diego.abrirCuenta(TipoCuenta::EMPRESARIAL);
    auto conjunta      = RepositorioCuentas::abrirMancomunada(TipoCuenta::PLUS, {"Valeria", "Diego"});

    ahorroValeria->depositar("2026-11-01", 5000);
    empDiego->depositar("2026-11-01", 3000);
    conjunta->depositar("2026-11-02", 2000);

    // 3. Operaciones con tasas segun calificacion
    ahorroValeria->pedirPrestamo("2026-11-05", 1000, valeria.getCalificacion());
    tcValeria->comprarConTarjeta("2026-11-08", 800, valeria.getCalificacion(), "Laptop");
    ahorroValeria->transferir("2026-11-10", *empDiego, 500, valeria.getCalificacion());
    empDiego->pedirPrestamo("2026-11-12", 2000, diego.getCalificacion());
    tcValeria->pagarDeuda("2026-11-15", 300, *ahorroValeria);   
    ahorroValeria->liquidar("2026-11-20", *ahorroValeria);      
    conjunta->transferir("2026-11-22", *ahorroValeria, 400, diego.getCalificacion());

    // Nueva opcion de mercado: con y sin consentimiento
    cout << "Nueva opcion con consentimiento: "
         << (t1.registrar("Adelanto de sueldo", 3, 6, true) ? "registrada" : "rechazada") << "\n";
    cout << "Nueva opcion sin consentimiento: "
         << (t1.registrar("Seguro opcional", 1, 2, false) ? "registrada" : "rechazada") << "\n";

    // 4. Estados de cuenta
    valeria.estadoDeCuenta("2026-11-30");                               
    valeria.estadoDeCuenta("2026-11-30", TipoCuenta::TARJETA_CREDITO);  
    valeria.estadoDeCuenta("2026-11-09");                              
    diego.estadoDeCuenta("2026-11-30");                             
    return 0;
}


