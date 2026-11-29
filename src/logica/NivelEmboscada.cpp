#include "NivelEmboscada.h"
#include "Rocket.h"
#include "Enemigo.h"
#include "Estructura.h"
#include "Proyectil.h"
#include "Recogible.h"
#include "MovOscilatorio.h"
#include "Eventos.h"

namespace {

constexpr float ANCHO_MUNDO = 4000.f;
constexpr float ALTO_MUNDO = 720.f;
constexpr float ANCHO_VISTA = 1280.f;

constexpr float SUELO = 548.f;
constexpr float HUECO_INI = 1500.f;
constexpr float HUECO_FIN = 1920.f;
constexpr float PUENTE_X = 1590.f;
constexpr float PUENTE_AMPLITUD = 45.f;
constexpr float PUENTE_OMEGA = 1.6f;
constexpr float INICIO_X = 100.f;
constexpr float V_CONVOY = 34.f;
constexpr float SEPARACION_BARRIL = 100.f;
const float CARRETA_X[3] = { 2400.f, 2900.f, 3400.f };
const float BARRIL_X[3] = { 2500.f, 3000.f, 3500.f };
const float SOLDADO_X[6] = { 2250.f, 2620.f, 2760.f, 3120.f, 3260.f, 3620.f };
constexpr float LIMITE_IZQ = 1940.f;
constexpr float LIMITE_DER = 3950.f;
constexpr float CRUCE_IZQ = 160.f;
constexpr float ESCOLTA_SOLDADO = 150.f;
constexpr float ESCOLTA_JINETE = -110.f;
constexpr float META_CONVOY = INICIO_X;
constexpr float RADIO_BARRIL = 110.f;
constexpr float DANIO_BARRIL = 120.f;
constexpr short MAX_SOLDADOS = 8;
constexpr float ZONA_OLEADAS = 1300.f;
constexpr float VISION_ALERTA = 700.f;
constexpr float SEGUIMIENTO_CAMARA = 5.f;
constexpr float CERCA_GRANADA = 160.f;
constexpr float CERCA_BARRIL = 200.f;
constexpr float ANCHO_GRUPO = 520.f;

void apoyarEnSuelo(Entidad *e) {
    e->setPosicion(e->getX(), SUELO - e->getAlto());
}
}

NivelEmboscada::NivelEmboscada()
    : posCamara(0.f),
      partesRestantes(3),
      correoEscapo(false),
      correoDetenido(false),
      convoyPaso(false),
      salidaCorreo(CARRETA_X[2]),
      crujido(0.f),
      intervaloOleada(6.f),
      tiempoOleada(0.f),
      vozInicio(false),
      agrupados(false),
      puente(nullptr),
      carretas{nullptr, nullptr, nullptr},
      barriles{nullptr, nullptr, nullptr},
      correo(nullptr),
      escoltaPie{nullptr, nullptr, nullptr},
      escoltaMonta{nullptr, nullptr, nullptr} {
    anchoMundo = ANCHO_MUNDO;
    altoMundo = ALTO_MUNDO;
    cenital = false;
    ySuelo = SUELO;
    huecoIni = HUECO_INI;
    huecoFin = HUECO_FIN;

    Rocket *r = new Rocket(INICIO_X, 0.f);
    apoyarEnSuelo(r);
    agregarEntidad(r);

    puente = new Estructura(EST_PUENTE, PUENTE_X, SUELO);
    puente->agregarModelo(new MovOscilatorio(SUELO, PUENTE_AMPLITUD, PUENTE_OMEGA, 0.f, true, PUENTE_X));
    agregarEntidad(puente);
    registrarPlataforma(puente);

    for (short i = 0; i < 3; ++i) {
        carretas[i] = new Estructura(EST_CARRETA, CARRETA_X[i], 0.f);
        apoyarEnSuelo(carretas[i]);
        agregarEntidad(carretas[i]);

        barriles[i] = new Estructura(EST_BARRIL, BARRIL_X[i], 0.f);
        apoyarEnSuelo(barriles[i]);
        agregarEntidad(barriles[i]);
    }

    const float antesX[] = { 520.f, 820.f, 980.f, 1100.f, 1240.f, 1360.f };
    const short antesAspecto[] = { 0, 1, 1, 2, 4, 3 };
    const bool antesCeremonial[] = { false, true, false, false, true, false };
    for (short i = 0; i < 6; ++i) {
        Enemigo *s = new Enemigo(antesX[i], 0.f);
        apoyarEnSuelo(s);
        s->fijarAspecto(antesAspecto[i]);
        s->fijarCeremonial(antesCeremonial[i]);
        s->fijarLimites(200.f, 1440.f);
        agregarEntidad(s);
    }

    for (short i = 0; i < 3; ++i) {
        escoltaPie[i] = ponerEscolta(CARRETA_X[i] + ESCOLTA_SOLDADO, 0);
        escoltaMonta[i] = ponerEscolta(CARRETA_X[i] + ESCOLTA_JINETE, 2);
    }

    const float extraX[] = { 2100.f, 2700.f, 3200.f, 3750.f };
    const short extraAspecto[] = { 1, 4, 3, 0 };
    const bool extraCeremonial[] = { true, true, true, false };
    for (short i = 0; i < 4; ++i) {
        Enemigo *s = new Enemigo(extraX[i], 0.f);
        apoyarEnSuelo(s);
        s->fijarAspecto(extraAspecto[i]);
        s->fijarCeremonial(extraCeremonial[i]);
        s->fijarMarcha(true);
        s->fijarLimites(CRUCE_IZQ, LIMITE_DER);
        agregarEntidad(s);
    }

    const float recoX[] = { 620.f, 1080.f, 1360.f, 2080.f, 2680.f, 3220.f, 3680.f };
    const short recoT[] = { RECO_MUNICION, RECO_GRANADA, RECO_FURIA, RECO_VIDA, RECO_MUNICION, RECO_GRANADA, RECO_FURIA };
    for (short i = 0; i < 7; ++i)
        agregarEntidad(new Recogible(recoT[i], recoX[i], SUELO - 186.f));
}

NivelEmboscada::~NivelEmboscada() {}

void NivelEmboscada::actualizar(float dt) {
    if (terminado) return;
    if (!vozInicio) {
        vozInicio = true;
        emitirEvento(EV_VOZ_EMBOSCADA);
        emitirEvento(EV_VOZ_SILENCIO);
    }
    Nivel::actualizar(dt);
    avanzarConvoy(dt);

    bool rueda = false;
    for (short i = 0; i < 3; ++i) {
        if (carretas[i] && carretas[i]->estaViva() && !carretas[i]->estaDestruida())
            rueda = true;
    }
    if (rueda) {
        crujido += dt;
        if (crujido >= 1.1f) {
            crujido = 0.f;
            emitirEvento(EV_CARRETA);
        }
    } else {
        crujido = 0.f;
    }

    for (short i = 0; i < 3; ++i) {
        if (barriles[i] && barriles[i]->consumirDestruccion()) {
            emitirEvento(EV_EXPLOSION);
            emitirEvento(EV_VOZ_POLVORA);
            emitirEvento(EV_VOZ_ESTALLIDO);
            explosionEn(barriles[i]->getCentroX(), barriles[i]->getCentroY(), RADIO_BARRIL, DANIO_BARRIL, true);
        }
    }
    for (short i = 0; i < 3; ++i) {
        if (carretas[i] && carretas[i]->consumirDestruccion()) {
            --partesRestantes;
            salidaCorreo = carretas[i]->getX();
            emitirEvento(EV_TAREA_COMPLETADA);
            emitirEvento(EV_VOZ_CONVOY);
            emitirEvento(EV_VOZ_ESTALLIDO);
        }
    }

    if (partesRestantes <= 0 && !correo && !correoDetenido && !correoEscapo) soltarCorreo();

    revisarCorreo();

    bool huboGranada = false;
    bool huboDisparo = false;
    for (short ev : eventos) {
        if (ev == EV_GRANADA) huboGranada = true;
        else if (ev == EV_DISPARO_ROCKET) huboDisparo = true;
    }
    if (huboGranada) {
        const Proyectil *granada = nullptr;
        for (Entidad *e : entidades) {
            if (e->clase() != CLASE_PROYECTIL) continue;
            const Proyectil *p = static_cast<const Proyectil *>(e);
            if (p->esDeRocket() && p->esBombeado() && !p->yaExplotado())
                granada = p;
        }
        if (granada) {
            for (Entidad *e : entidades) {
                if (e->clase() != CLASE_ENEMIGO || !e->estaViva()) continue;
                const float dx = e->getCentroX() - granada->getDestinoX();
                const float dy = e->getCentroY() - granada->getDestinoY();
                if (dx * dx + dy * dy <= CERCA_GRANADA * CERCA_GRANADA) {
                    emitirEvento(EV_VOZ_CUBRANSE);
                    break;
                }
            }
        }
    }
    if (huboDisparo && rocket) {
        for (short i = 0; i < 3; ++i) {
            Estructura *barril = barriles[i];
            if (!barril || !barril->estaViva() || barril->estaDestruida()) continue;
            const float dx = barril->getCentroX() - rocket->getCentroX();
            const float dy = barril->getCentroY() - rocket->getCentroY();
            if (dx * dx + dy * dy <= CERCA_BARRIL * CERCA_BARRIL) {
                emitirEvento(EV_VOZ_POLVORA);
                break;
            }
        }
    }

    float x0 = 1.0e9f;
    float x1 = -1.0e9f;
    int juntos = 0;
    for (Entidad *e : entidades) {
        if (e->clase() != CLASE_ENEMIGO || !e->estaViva()) continue;
        ++juntos;
        if (e->getX() < x0) x0 = e->getX();
        if (e->getX() > x1) x1 = e->getX();
    }
    const bool ahoraJuntos = juntos >= 3 && x1 - x0 <= ANCHO_GRUPO;
    if (ahoraJuntos && !agrupados) emitirEvento(EV_VOZ_CONVOY);
    agrupados = ahoraJuntos;

    if (rocket->getX() > ZONA_OLEADAS) {
        tiempoOleada += dt;
        if (tiempoOleada >= intervaloOleada) {
            tiempoOleada = 0.f;
            generarOleada();
        }
    }

    moverCamara(dt);

    if (rocket->getVidas() <= 0 || correoEscapo || convoyPaso) terminar(false);
    else if (partesRestantes <= 0) terminar(true);
}

void NivelEmboscada::revisarCorreo() {
    if (!correo) return;
    if (!correo->estaViva()) {
        correoDetenido = true;
        correo = nullptr;
    } else if (correo->getX() <= META_CONVOY) {
        correoEscapo = true;
    }
}

void NivelEmboscada::asentarEnCamino(Entidad *e) {
    if (!e || !e->estaViva()) return;
    float ny = SUELO - e->getAlto();
    const float cx = e->getCentroX();
    if (puente && cx > HUECO_INI && cx < HUECO_FIN)
        ny = puente->getY() - e->getAlto();
    e->setPosicion(e->getX(), ny);
}

void NivelEmboscada::avanzarConvoy(float dt) {
    const float paso = V_CONVOY * dt;
    for (short i = 0; i < 3; ++i) {
        Estructura *carreta = carretas[i];
        if (!carreta || !carreta->estaViva() || carreta->estaDestruida()) continue;
        carreta->setPosicion(carreta->getX() - paso, carreta->getY());
        asentarEnCamino(carreta);
        if (carreta->getX() <= META_CONVOY)
            convoyPaso = true;
        Estructura *barril = barriles[i];
        if (barril && barril->estaViva() && !barril->estaDestruida())
            barril->setPosicion(carreta->getX() + SEPARACION_BARRIL, carreta->getY() + carreta->getAlto() - barril->getAlto());
        cuidarEscolta(carreta, escoltaPie[i], carreta->getX() + ESCOLTA_SOLDADO, 0);
        cuidarEscolta(carreta, escoltaMonta[i], carreta->getX() + ESCOLTA_JINETE, 2);
    }
    for (Entidad *e : obtenerEntidades()) {
        if (e->clase() == CLASE_ENEMIGO && e->estaViva())
            asentarEnCamino(e);
    }
}

void NivelEmboscada::alBorrar(Entidad *e) {
    if (e == correo) {
        correoDetenido = true;
        correo = nullptr;
    }
    if (e == puente) puente = nullptr;
    for (short i = 0; i < 3; ++i) {
        if (carretas[i] == e) carretas[i] = nullptr;
        if (barriles[i] == e) barriles[i] = nullptr;
        if (escoltaPie[i] == e) escoltaPie[i] = nullptr;
        if (escoltaMonta[i] == e) escoltaMonta[i] = nullptr;
    }
    Nivel::alBorrar(e);
}

Enemigo *NivelEmboscada::ponerEscolta(float x, short aspecto) {
    if (x < 20.f) x = 20.f;
    else if (x > LIMITE_DER) x = LIMITE_DER;
    Enemigo *s = new Enemigo(x, 0.f);
    apoyarEnSuelo(s);
    s->fijarAspecto(aspecto);
    s->fijarMarcha(true);
    s->fijarLimites(CRUCE_IZQ, LIMITE_DER);
    agregarEntidad(s);
    return s;
}

void NivelEmboscada::cuidarEscolta(Estructura *carreta, Enemigo *&puesto, float x, short aspecto) {
    if (!carreta || !carreta->estaViva() || carreta->estaDestruida())
        return;
    if (x < 20.f) x = 20.f;
    else if (x > LIMITE_DER) x = LIMITE_DER;
    if (!puesto || !puesto->estaViva())
        puesto = ponerEscolta(x, aspecto);
    else
        puesto->setPosicion(x, puesto->getY());
}

void NivelEmboscada::soltarCorreo() {
    correo = new Enemigo(salidaCorreo, 0.f);
    apoyarEnSuelo(correo);
    correo->fijarCorreo(true);
    correo->fijarMarcha(true);
    correo->fijarAspecto(2);
    correo->fijarLimites(0.f, LIMITE_DER);
    agregarEntidad(correo);
    emitirEvento(EV_CORREO_HUYE);
}

void NivelEmboscada::generarOleada() {
    if (contarVivos(CLASE_ENEMIGO) >= MAX_SOLDADOS) return;

    float sx = posCamara + ANCHO_VISTA + 40.f;
    if (sx < LIMITE_IZQ + 20.f) sx = LIMITE_IZQ + 20.f;
    if (sx > LIMITE_DER) sx = LIMITE_DER;

    Enemigo *s = new Enemigo(sx, 0.f);
    apoyarEnSuelo(s);
    s->fijarAspecto(static_cast<short>(int(sx / 90.f) % 5));
    s->fijarMarcha(true);
    s->fijarLimites(0.f, LIMITE_DER);
    s->fijarAlcanceVision(VISION_ALERTA);
    agregarEntidad(s);
    emitirEvento(EV_VOZ_REY);
}

void NivelEmboscada::moverCamara(float dt) {

    const float objetivo = rocket->getX() - 400.f;
    float k = SEGUIMIENTO_CAMARA * dt;
    if (k > 1.f) k = 1.f;
    posCamara += (objetivo - posCamara) * k;
    if (posCamara < 0.f) posCamara = 0.f;
    else if (posCamara > ANCHO_MUNDO - ANCHO_VISTA) posCamara = ANCHO_MUNDO - ANCHO_VISTA;
    camaraX = posCamara;
}

bool NivelEmboscada::victoria() const { return terminado && ganado; }
bool NivelEmboscada::derrota() const { return terminado && !ganado; }

short NivelEmboscada::getPartesRestantes() const { return partesRestantes; }
bool NivelEmboscada::correoEnFuga() const { return correo != nullptr; }
bool NivelEmboscada::getCorreoEscapo() const { return correoEscapo; }
float NivelEmboscada::getHuecoInicio() const { return HUECO_INI; }
float NivelEmboscada::getHuecoFin() const { return HUECO_FIN; }
float NivelEmboscada::getFinCamino() const { return META_CONVOY; }
bool NivelEmboscada::getConvoyPaso() const { return convoyPaso; }
Estructura *NivelEmboscada::getPuente() const { return puente; }
