#include <iomanip>
#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>
using namespace std;

enum class TipoSector { TREPADORA, ARBOL, ORNAMENTAL, BONSAI };

// Prototipo base

class Planta {
protected:
    string nombre, especie, luz;
    double alturaCm, precio;
public:
    Planta(string n, string e, double h, double p, string l)
        : nombre(move(n)), especie(move(e)), luz(move(l)), alturaCm(h), precio(p) {}
    virtual ~Planta() = default;

    virtual unique_ptr<Planta> clone() const = 0;  
    virtual TipoSector sector() const = 0;
    virtual string detalle() const = 0;           

    void setAltura(double h) { alturaCm = h; }
    double getAltura() const { return alturaCm; }
    double getPrecio() const { return precio; }
    void mostrar() const {
        cout << "   " << left << setw(14) << nombre << setw(22) << especie << right
             << setw(6) << alturaCm << " cm  S/" << setw(6) << precio
             << "  luz: " << luz << " | " << detalle() << "\n";
    }
};

class Trepadora : public Planta {
    string soporte; double longitudMaxM;
public:
    Trepadora(string n, string e, double h, double p, string l, string s, double lm)
        : Planta(n, e, h, p, l), soporte(move(s)), longitudMaxM(lm) {}
    unique_ptr<Planta> clone() const override { return make_unique<Trepadora>(*this); }
    TipoSector sector() const override { return TipoSector::TREPADORA; }
    string detalle() const override { return "soporte: " + soporte + ", crece hasta " + to_string((int)longitudMaxM) + " m"; }
};

class ArbolNormal : public Planta {
    double alturaAdultaM; bool perenne;
public:
    ArbolNormal(string n, string e, double h, double p, string l, double ha, bool pe)
        : Planta(n, e, h, p, l), alturaAdultaM(ha), perenne(pe) {}
    unique_ptr<Planta> clone() const override { return make_unique<ArbolNormal>(*this); }
    TipoSector sector() const override { return TipoSector::ARBOL; }
    string detalle() const override { return "adulto: " + to_string((int)alturaAdultaM) + " m, " + (perenne ? "perenne" : "caduco"); }
};

class Ornamental : public Planta {
    string colorFlor, epoca;
public:
    Ornamental(string n, string e, double h, double p, string l, string c, string ep)
        : Planta(n, e, h, p, l), colorFlor(move(c)), epoca(move(ep)) {}
    unique_ptr<Planta> clone() const override { return make_unique<Ornamental>(*this); }
    TipoSector sector() const override { return TipoSector::ORNAMENTAL; }
    string detalle() const override { return "flor " + colorFlor + ", florece en " + epoca; }
};

class Bonsai : public Planta {
    string estilo; int edadAnios;
    vector<string> cuidados;   // contenedor propio: la copia debe ser profunda
public:
    Bonsai(string n, string e, double h, double p, string l, string es, int ed, vector<string> c)
        : Planta(n, e, h, p, l), estilo(move(es)), edadAnios(ed), cuidados(move(c)) {}
    unique_ptr<Planta> clone() const override { return make_unique<Bonsai>(*this); }
    TipoSector sector() const override { return TipoSector::BONSAI; }
    void agregarCuidado(const string& c) { cuidados.push_back(c); }
    size_t totalCuidados() const { return cuidados.size(); }
    string detalle() const override { return "estilo " + estilo + ", " + to_string(edadAnios) + " anios, cuidados: " + to_string(cuidados.size()); }
};


// Catalogo de prototipos

class CatalogoPrototipos {
    map<string, unique_ptr<Planta>> prototipos;
public:
    void registrar(const string& clave, unique_ptr<Planta> p) { prototipos[clave] = move(p); }
    unique_ptr<Planta> crear(const string& clave) const {
        auto it = prototipos.find(clave);
        return it == prototipos.end() ? nullptr : it->second->clone();  
    }
};

class Sector {
    string nombre; TipoSector tipo;
    vector<unique_ptr<Planta>> plantas;
public:
    Sector(string n, TipoSector t) : nombre(move(n)), tipo(t) {}
    bool agregar(unique_ptr<Planta> p) {
        if (p->sector() != tipo) return false;   
        plantas.push_back(move(p));
        return true;
    }
    void mostrar() const {
        cout << "\n" << nombre << " (" << plantas.size() << " plantas)\n";
        for (const auto& p : plantas) p->mostrar();
    }
    size_t cantidad() const { return plantas.size(); }
    double valor() const { double v = 0; for (const auto& p : plantas) v += p->getPrecio(); return v; }
    const string& getNombre() const { return nombre; }
};

class Vivero {
    CatalogoPrototipos cat;
    vector<Sector> sectores;
    Sector& sectorDe(TipoSector t) { return sectores[static_cast<int>(t)]; }
public:
    Vivero() {
        sectores.emplace_back("Trepadoras", TipoSector::TREPADORA);
        sectores.emplace_back("Arboles normales", TipoSector::ARBOL);
        sectores.emplace_back("Ornamentales", TipoSector::ORNAMENTAL);
        sectores.emplace_back("Bonsais", TipoSector::BONSAI);

        // Cada prototipo se inicializa una sola vez
        cat.registrar("jazmin",       make_unique<Trepadora>("Jazmin", "Jasminum officinale", 120, 18, "sol parcial", "reja", 6));
        cat.registrar("bugambilia",   make_unique<Trepadora>("Bugambilia", "Bougainvillea", 150, 25, "sol pleno", "pared", 8));
        cat.registrar("molle",        make_unique<ArbolNormal>("Molle", "Schinus molle", 100, 40, "sol pleno", 12, true));
        cat.registrar("palto",        make_unique<ArbolNormal>("Palto", "Persea americana", 90, 55, "sol pleno", 10, true));
        cat.registrar("rosa",         make_unique<Ornamental>("Rosa", "Rosa chinensis", 40, 12, "sol pleno", "roja", "primavera"));
        cat.registrar("geranio",      make_unique<Ornamental>("Geranio", "Pelargonium", 30, 8, "sol parcial", "rosada", "todo el anio"));
        cat.registrar("bonsai-ficus", make_unique<Bonsai>("Bonsai Ficus", "Ficus retusa", 30, 150, "luz indirecta", "informal", 6, vector<string>{"riego diario", "poda trimestral"}));
        cat.registrar("bonsai-olmo",  make_unique<Bonsai>("Bonsai Olmo", "Ulmus parvifolia", 35, 220, "sol parcial", "escoba", 9, vector<string>{"riego interdiario", "poda mensual", "abono"}));
    }
    const CatalogoPrototipos& catalogo() const { return cat; }

    
    bool agregarPlanta(const string& clave, int cantidad = 1, double alturaCm = -1) {
        for (int i = 0; i < cantidad; ++i) {
            auto p = cat.crear(clave);
            if (!p) return false;
            if (alturaCm > 0) p->setAltura(alturaCm);   // atributo ajustado en el clon
            TipoSector t = p->sector();
            sectorDe(t).agregar(move(p));
        }
        return true;
    }
    void inventario() const {
        for (const auto& s : sectores) s.mostrar();
        cout << "\nResumen:\n";
        for (const auto& s : sectores)
            cout << "   " << left << setw(18) << s.getNombre() << right << setw(3) << s.cantidad()
                 << " plantas  valor S/" << s.valor() << "\n";
    }
};

int main() {
    cout << fixed << setprecision(0);
    Vivero v;

    // 1. Seleccion de plantas: cada llamada clona un prototipo ya inicializado
    v.agregarPlanta("jazmin", 2);
    v.agregarPlanta("bugambilia");
    v.agregarPlanta("molle", 2, 150);  
    v.agregarPlanta("rosa", 3);
    v.agregarPlanta("geranio", 2);
    v.agregarPlanta("bonsai-ficus", 2);
    v.agregarPlanta("bonsai-olmo");
    cout << "Clave inexistente 'orquidea': " << (v.agregarPlanta("orquidea") ? "agregada" : "no existe en el catalogo") << "\n";

    v.inventario();

    // 2. Verificacion de independencia entre clones y prototipo
    cout << "\n--- Verificacion de clonacion ---\n";
    auto a = v.catalogo().crear("jazmin");
    auto b = v.catalogo().crear("jazmin");
    a->setAltura(200);
    cout << "Altura del clon a: " << a->getAltura() << " | clon b: " << b->getAltura()
         << " | son el mismo objeto? " << (a.get() == b.get() ? "SI" : "NO") << "\n";

    auto b1 = v.catalogo().crear("bonsai-ficus");
    dynamic_cast<Bonsai*>(b1.get())->agregarCuidado("abono quincenal");
    auto b2 = v.catalogo().crear("bonsai-ficus");
    cout << "Cuidados del bonsai modificado: " << dynamic_cast<Bonsai*>(b1.get())->totalCuidados()
         << " | de un clon nuevo: " << dynamic_cast<Bonsai*>(b2.get())->totalCuidados() << "\n";
    return 0;
}


