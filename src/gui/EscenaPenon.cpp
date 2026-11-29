#include "EscenaPenon.h"

#include "AgenteTipos.h"
#include "Capitan.h"
#include "Enemigo.h"
#include "Estructura.h"
#include "Eventos.h"
#include "Juego.h"
#include "NivelPenon.h"
#include "Proyectil.h"
#include "Recogible.h"
#include "Rocket.h"
#include "Sonido.h"

#include <QFont>
#include <QFontMetrics>
#include <QImage>
#include <QGraphicsEllipseItem>
#include <QGraphicsPixmapItem>
#include <QGraphicsRectItem>
#include <QPainter>

#include <algorithm>
#include <cmath>

namespace {
const float kVistaAncho = 1280.f;
const float kVistaAlto = 720.f;

QPixmap voltear(const QPixmap &cuadro) {
    return cuadro.transformed(QTransform().scale(-1, 1), Qt::SmoothTransformation);
}

QPixmap circulo(const QColor &color, int diametro) {
    QPixmap mapa(diametro, diametro);
    mapa.fill(Qt::transparent);
    QPainter pintor(&mapa);
    pintor.setRenderHint(QPainter::Antialiasing);
    pintor.setBrush(color);
    pintor.setPen(Qt::NoPen);
    pintor.drawEllipse(1, 1, diametro - 2, diametro - 2);
    return mapa;
}

QPixmap balaBrillante(const QColor &color, int diametro, bool furia) {
    const int lado = diametro + 10;
    QPixmap mapa(lado, lado);
    mapa.fill(Qt::transparent);
    QPainter pintor(&mapa);
    pintor.setRenderHint(QPainter::Antialiasing);
    pintor.setPen(Qt::NoPen);
    pintor.setBrush(furia ? QColor(255, 70, 16, 120) : QColor(color.red(), color.green(), color.blue(), 90));
    pintor.drawEllipse(0, 0, lado - 1, lado - 1);
    pintor.setPen(QPen(furia ? QColor(70, 8, 4) : QColor(36, 18, 6), 2));
    pintor.setBrush(color);
    pintor.drawEllipse(5, 5, diametro - 1, diametro - 1);
    pintor.setPen(Qt::NoPen);
    pintor.setBrush(furia ? QColor(255, 214, 120) : QColor(255, 248, 214));
    const int nucleo = qMax(6, diametro / 3);
    pintor.drawEllipse(5 + (diametro - nucleo) / 2, 5 + (diametro - nucleo) / 2, nucleo, nucleo);
    return mapa;
}

QImage sinRotulo(QImage img) {
    auto esRotulo = [](QRgb p) {
        if (qAlpha(p) < 28)
            return false;
        const int r = qRed(p);
        const int g = qGreen(p);
        const int b = qBlue(p);
        if (r > 210 && g > 210 && b > 210)
            return true;
        return b > r + 12 && b > 60 && r < 140 && g < 180;
    };
    int x0 = 0;
    while (x0 < img.width() / 2) {
        int rotulo = 0;
        int otro = 0;
        for (int y = 0; y < img.height(); ++y) {
            const QRgb p = img.pixel(x0, y);
            if (qAlpha(p) < 28)
                continue;
            const int r = qRed(p);
            const int g = qGreen(p);
            const int b = qBlue(p);
            if (r < 45 && g < 45 && b < 45)
                continue;
            if (esRotulo(p))
                ++rotulo;
            else
                ++otro;
        }
        if (rotulo > 0 && rotulo >= otro) {
            ++x0;
            continue;
        }
        if (rotulo == 0 && otro == 0) {
            ++x0;
            continue;
        }
        break;
    }
    if (x0 > 4)
        img = img.copy(x0, 0, img.width() - x0, img.height());

    int y0 = 0;
    while (y0 < img.height() / 2) {
        int rotulo = 0;
        int otro = 0;
        for (int x = 0; x < img.width(); ++x) {
            const QRgb p = img.pixel(x, y0);
            if (qAlpha(p) < 28)
                continue;
            const int r = qRed(p);
            const int g = qGreen(p);
            const int b = qBlue(p);
            if (r < 45 && g < 45 && b < 45)
                continue;
            if (esRotulo(p))
                ++rotulo;
            else
                ++otro;
        }
        if ((rotulo > 0 && rotulo >= otro) || (rotulo == 0 && otro == 0)) {
            ++y0;
            continue;
        }
        break;
    }
    if (y0 > 4)
        img = img.copy(0, y0, img.width(), img.height() - y0);
    return img;
}

QPixmap ajustar(const QImage &img) {
    int x0 = img.width();
    int y0 = img.height();
    int x1 = -1;
    int y1 = -1;
    for (int yy = 0; yy < img.height(); ++yy) {
        for (int xx = 0; xx < img.width(); ++xx) {
            if (qAlpha(img.pixel(xx, yy)) < 28)
                continue;
            if (xx < x0) x0 = xx;
            if (yy < y0) y0 = yy;
            if (xx > x1) x1 = xx;
            if (yy > y1) y1 = yy;
        }
    }
    if (x1 < x0)
        return {};
    return QPixmap::fromImage(img.copy(x0, y0, x1 - x0 + 1, y1 - y0 + 1));
}

QVector<QPixmap> cuadros(const QPixmap &hoja, std::initializer_list<QRect> zonas, bool quitarRotulo = false) {
    QVector<QPixmap> salida;
    if (hoja.isNull())
        return salida;
    for (const QRect &zona : zonas) {
        const QRect recorte = zona.intersected(hoja.rect());
        if (recorte.isEmpty())
            continue;
        QImage img = hoja.copy(recorte).toImage().convertToFormat(QImage::Format_ARGB32);
        if (quitarRotulo)
            img = sinRotulo(img);
        const QPixmap cuadro = ajustar(img);
        if (cuadro.isNull() || cuadro.width() < 36 || cuadro.height() < 36)
            continue;
        if (quitarRotulo && cuadro.height() < cuadro.width() * 0.55f)
            continue;
        salida.push_back(cuadro);
    }
    return salida;
}

int lineaApoyo(const QPixmap &cuadro, float fraccion = 0.55f) {
    const QImage img = cuadro.toImage();
    const int ancho = img.width();
    const int necesario = qMax(6, int(ancho * fraccion));
    for (int y = img.height() - 1; y >= 0; --y) {
        int n = 0;
        int x0 = ancho;
        int x1 = -1;
        for (int x = 0; x < ancho; ++x) {
            if (qAlpha(img.pixel(x, y)) <= 24)
                continue;
            ++n;
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
        }
        if (n >= 6 && (x1 - x0 + 1) >= necesario)
            return y;
    }
    return qMax(0, img.height() - 1);
}

int lineaSuperficie(const QPixmap &cuadro) {
    const QImage img = cuadro.toImage();
    const int ancho = img.width();
    const int necesario = qMax(8, int(ancho * 0.5f));
    for (int y = 0; y < img.height(); ++y) {
        int n = 0;
        int x0 = ancho;
        int x1 = -1;
        for (int x = 0; x < ancho; ++x) {
            if (qAlpha(img.pixel(x, y)) <= 24)
                continue;
            ++n;
            if (x < x0) x0 = x;
            if (x > x1) x1 = x;
        }
        if (n >= 6 && (x1 - x0 + 1) >= necesario)
            return y;
    }
    return 0;
}

QPixmap pieza(const QPixmap &hoja, const QRect &zona) {
    const QVector<QPixmap> lista = cuadros(hoja, {zona});
    return lista.isEmpty() ? QPixmap() : lista.first();
}
}

EscenaPenon::EscenaPenon(short dificultad) {
    setSceneRect(0, 0, 3920, 720);
    setBackgroundBrush(QColor(150, 176, 186));
    sonidos = new Sonido(this, NIVEL_PENON);
    juego = new Juego();
    juego->iniciarNivel(NIVEL_PENON, dificultad);
    nivel = dynamic_cast<NivelPenon *>(juego->nivelActivo());
    if (nivel)
        setSceneRect(0, 0, nivel->getAnchoMundo(), nivel->getAltoMundo());
    cargarSprites();
    armarMundo();
}

EscenaPenon::~EscenaPenon() {
    delete sonidos;
    delete juego;
}

void EscenaPenon::cargarSprites() {
    const QPixmap rocket(QStringLiteral(":/nivel1/sprites_rocket.png"));
    caminar = cuadros(rocket, {QRect(18, 36, 153, 139), QRect(188, 36, 145, 139), QRect(353, 36, 147, 139),
                               QRect(521, 36, 144, 139), QRect(691, 36, 134, 139), QRect(847, 36, 147, 139)}, false);
    espera = cuadros(rocket, {QRect(18, 36, 153, 139)}, false);
    saltar = cuadros(rocket, {QRect(17, 1159, 144, 138), QRect(186, 1159, 151, 138), QRect(367, 1159, 121, 138),
                              QRect(522, 1159, 140, 138), QRect(686, 1159, 143, 138), QRect(862, 1159, 144, 138)}, false);
    disparar = cuadros(rocket, {QRect(20, 406, 162, 139), QRect(189, 406, 143, 139), QRect(356, 406, 167, 139),
                                QRect(527, 406, 171, 139), QRect(699, 406, 135, 139), QRect(852, 406, 148, 139)}, false);
    lanzar = cuadros(rocket, {QRect(368, 595, 167, 141), QRect(542, 595, 121, 141), QRect(699, 595, 131, 141)}, false);
    impulso = cuadros(rocket, {QRect(14, 783, 157, 150), QRect(182, 783, 161, 150),
                               QRect(355, 783, 149, 150), QRect(527, 783, 144, 150)}, false);
    furia = cuadros(rocket, {QRect(15, 1340, 164, 155), QRect(198, 1340, 140, 155), QRect(522, 1340, 140, 155)}, false);
    agachar = cuadros(rocket, {QRect(846, 263, 166, 98)}, false);
    rocketDanio = cuadros(rocket, {QRect(522, 960, 148, 151), QRect(684, 960, 147, 151)}, false);
    rocketMuerte = cuadros(rocket, {QRect(684, 960, 147, 151), QRect(851, 960, 154, 151)}, false);

    const QPixmap capitan(QStringLiteral(":/nivel3/capitan_acciones.png"));
    capitanEspera = cuadros(capitan, {QRect(71, 45, 114, 161), QRect(302, 45, 109, 161), QRect(513, 45, 106, 158),
                                       QRect(754, 45, 115, 159), QRect(1000, 45, 107, 159), QRect(1255, 45, 109, 160),
                                       QRect(1500, 45, 103, 161), QRect(1724, 46, 99, 160)}, false);
    capitanCamina = cuadros(capitan, {QRect(71, 257, 115, 140), QRect(300, 257, 114, 135), QRect(511, 257, 110, 134),
                                       QRect(752, 257, 114, 132), QRect(1000, 258, 111, 135), QRect(1256, 260, 106, 134),
                                       QRect(1494, 263, 110, 131), QRect(1717, 265, 113, 129)}, false);
    capitanTromba = cuadros(capitan, {QRect(70, 443, 110, 138), QRect(297, 451, 110, 131), QRect(506, 444, 110, 137),
                                       QRect(752, 435, 106, 135), QRect(1001, 442, 106, 128), QRect(1250, 441, 113, 139),
                                       QRect(1498, 450, 112, 131), QRect(1716, 458, 105, 123)}, false);
    capitanSalto = cuadros(capitan, {QRect(71, 626, 89, 139), QRect(297, 634, 101, 125), QRect(512, 633, 103, 128),
                                      QRect(752, 634, 106, 127), QRect(997, 632, 102, 126), QRect(1259, 639, 111, 128),
                                      QRect(1507, 645, 113, 123), QRect(1730, 653, 92, 112)}, false);
    capitanCanon = cuadros(capitan, {QRect(66, 815, 107, 150), QRect(286, 816, 150, 149), QRect(504, 818, 145, 149),
                                      QRect(747, 816, 150, 151), QRect(991, 824, 154, 144), QRect(1254, 827, 140, 143),
                                      QRect(1500, 835, 143, 132), QRect(1716, 834, 114, 137)}, false);
    capitanAcosa = cuadros(capitan, {QRect(68, 1014, 125, 153), QRect(295, 1015, 139, 152), QRect(509, 1017, 147, 145),
                                      QRect(763, 1017, 159, 144), QRect(988, 1020, 202, 145), QRect(1237, 1023, 195, 149),
                                      QRect(1505, 1019, 104, 154)}, false);
    capitanGiro = cuadros(capitan, {QRect(74, 1211, 116, 140), QRect(294, 1216, 147, 134), QRect(518, 1214, 178, 137),
                                     QRect(761, 1218, 178, 134), QRect(981, 1218, 162, 135), QRect(1239, 1217, 148, 147)}, false);
    capitanRepliegue = cuadros(capitan, {QRect(73, 1381, 116, 136), QRect(276, 1383, 124, 137), QRect(514, 1388, 135, 135),
                                          QRect(759, 1394, 120, 129), QRect(995, 1397, 118, 128), QRect(1231, 1402, 121, 127),
                                          QRect(1504, 1407, 116, 122)}, false);
    capitanRueda = cuadros(capitan, {QRect(71, 1584, 115, 112), QRect(296, 1589, 111, 99), QRect(501, 1602, 125, 86),
                                      QRect(769, 1618, 151, 70), QRect(979, 1628, 153, 62), QRect(1226, 1652, 140, 37),
                                      QRect(1517, 1652, 122, 37)}, false);
    capitanMuerte = cuadros(capitan, {QRect(76, 1757, 137, 113), QRect(283, 1757, 149, 112), QRect(479, 1760, 163, 112),
                                       QRect(762, 1795, 136, 73), QRect(986, 1813, 162, 54), QRect(1236, 1821, 146, 44)}, false);
    marcoVida = QPixmap(QStringLiteral(":/nivel3/vida_capitan.png"));

    const QPixmap batalla(QStringLiteral(":/nivel3/batalla.png"));
    canonCuadros = cuadros(batalla, {QRect(16, 31, 290, 245), QRect(320, 31, 300, 245),
                                      QRect(630, 31, 310, 245), QRect(950, 31, 290, 245)});
    for (QPixmap &cuadro : canonCuadros)
        cuadro = voltear(cuadro);
    balaCanon = cuadros(batalla, {QRect(109, 437, 86, 84)});
    explosion = cuadros(batalla, {QRect(326, 333, 279, 263), QRect(637, 333, 287, 263), QRect(953, 333, 284, 263)});
    banderaCuadros = cuadros(batalla, {QRect(44, 635, 157, 276), QRect(357, 635, 222, 276),
                                        QRect(643, 635, 264, 276), QRect(956, 635, 272, 276)});
    viento = cuadros(batalla, {QRect(24, 945, 246, 277), QRect(356, 945, 225, 277),
                                QRect(658, 945, 244, 277), QRect(973, 945, 250, 277)});
    QImage filo(180, 130, QImage::Format_ARGB32_Premultiplied);
    filo.fill(Qt::transparent);
    QPainter tinta(&filo);
    tinta.setRenderHint(QPainter::Antialiasing, true);
    tinta.setPen(QPen(QColor(255, 228, 150, 230), 8, Qt::SolidLine, Qt::RoundCap));
    tinta.drawArc(QRect(8, 18, 160, 96), 20 * 16, 150 * 16);
    tinta.setPen(QPen(QColor(255, 255, 245, 240), 3, Qt::SolidLine, Qt::RoundCap));
    tinta.drawArc(QRect(14, 26, 148, 80), 28 * 16, 136 * 16);
    tinta.end();
    tajoCuadro = QPixmap::fromImage(filo);

    const QPixmap plataformas(QStringLiteral(":/nivel3/plataformas.png"));
    suelos = cuadros(plataformas, {QRect(26, 116, 262, 181), QRect(338, 116, 262, 181),
                                    QRect(654, 116, 257, 181), QRect(969, 116, 257, 181)});
    losas = cuadros(plataformas, {QRect(18, 386, 280, 217), QRect(357, 386, 230, 217), QRect(637, 386, 284, 217)});
    arco = pieza(plataformas, QRect(328, 898, 283, 284));
    ruina = pieza(plataformas, QRect(647, 898, 276, 284));
    arbolCima = pieza(plataformas, QRect(971, 898, 252, 284));

    const QPixmap vegetacion(QStringLiteral(":/nivel3/vegetacion.png"));
    const QVector<QPixmap> selva = cuadros(vegetacion, {
        QRect(9, 13, 373, 486), QRect(422, 13, 340, 486), QRect(774, 13, 367, 486), QRect(1182, 13, 336, 486),
        QRect(15, 526, 394, 427), QRect(426, 526, 351, 427), QRect(785, 526, 344, 427), QRect(1156, 526, 365, 427)});
    for (int i = 0; i < selva.size(); ++i) {
        if (i < 4)
            arboles.append(selva.at(i));
        else if (i < 6)
            helechos.append(selva.at(i));
        else
            rocas.append(selva.at(i));
    }

    prepararHud(QPixmap(QStringLiteral(":/nivel1/sprint_vidas_municion.png")));

    const QPixmap hojaIconos(QStringLiteral(":/nivel1/sprint_iconos.png"));
    iconos = {
        hojaIconos.copy(200, 41, 735, 426),
        hojaIconos.copy(189, 534, 738, 456),
        hojaIconos.copy(219, 1005, 624, 470),
        hojaIconos.copy(203, 1485, 660, 562)
    };
}

void EscenaPenon::prepararHud(const QPixmap &hoja) {
    if (!hoja.isNull())
        prepararMarcador(hoja.toImage().convertToFormat(QImage::Format_ARGB32), piezasHud);
}

void EscenaPenon::armarMundo() {
    if (!nivel)
        return;
    const float piso = nivel->getSuelo();
    const float hueco0 = nivel->getHuecoInicio();
    const float hueco1 = nivel->getHuecoFin();
    const float ancho = nivel->getAnchoMundo();
    const float cima = nivel->getBanderaY() + 32.f;

    auto ponerCapa = [this](const QPixmap &imagen, float x, float y, qreal z, float avance,
                            float deriva = 0.f, float ciclo = 0.f, float opacidad = 1.f) {
        if (imagen.isNull())
            return;
        auto *trozo = addPixmap(imagen);
        trozo->setPos(x, y);
        trozo->setZValue(z);
        trozo->setOpacity(opacidad);
        capas.append({trozo, x, y, avance, deriva, ciclo});
    };

    const QPixmap cielo(QStringLiteral(":/nivel1/cielo.png"));
    if (!cielo.isNull()) {
        setBackgroundBrush(cielo.toImage().pixelColor(160, 40));
        QPixmap lejos = cielo.scaledToHeight(720, Qt::SmoothTransformation);
        if (lejos.width() < 1700)
            lejos = cielo.scaled(1700, 720, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
        ponerCapa(lejos, -180.f, 0.f, 0.05, 0.08);
    }

    const QPixmap niebla(QStringLiteral(":/nivel1/niebla.png"));
    if (!niebla.isNull()) {
        const QPixmap banda = ajustar(niebla.toImage().convertToFormat(QImage::Format_ARGB32)).scaledToWidth(1680, Qt::SmoothTransformation);
        if (!banda.isNull()) {
            for (float x = -float(banda.width()); x <= float(banda.width()); x += banda.width())
                ponerCapa(banda, x, 300.f, 0.12, 0.f, 28.f, float(banda.width()), 0.9);
        }
    }

    const QPixmap camino(QStringLiteral(":/nivel1/camino.png"));
    const QPixmap abismo(QStringLiteral(":/nivel1/avismo.png"));
    const float filaCamino = 316.f;
    const float filaAbismo = 324.f;
    const float baseCamino = 508.f;
    const float escala = (712.f - piso) / (baseCamino - filaCamino);
    const float yCamino = piso - filaCamino * escala;
    const float yAbismo = piso - filaAbismo * escala;
    auto escalar = [escala](const QPixmap &pieza) {
        return pieza.scaled(qMax(1, qRound(pieza.width() * escala)),
                            qMax(1, qRound(pieza.height() * escala)),
                            Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    };

    if (!abismo.isNull() && !camino.isNull()) {
        const int corte = 1320;
        const int labio = 1514;
        const QPixmap borde = escalar(abismo.copy(corte, 0, abismo.width() - corte, abismo.height()));
        const QPixmap vuelto = borde.transformed(QTransform().scale(-1, 1), Qt::FastTransformation);
        const float labioLocal = (labio - corte) * escala;
        const float xIzq = hueco0 - labioLocal;
        const float xDer = hueco1 - (borde.width() - labioLocal);
        const int largoIzq = qMin(camino.width(), qRound((xIzq + 40.f) / escala));
        ponerCapa(escalar(camino.copy(0, 0, largoIzq, camino.height())), 0.f, yCamino, 0.4, 1.f);
        ponerCapa(borde, xIzq, yAbismo, 0.46, 1.f);
        ponerCapa(vuelto, xDer, yAbismo, 0.46, 1.f);
        float x = xDer + borde.width() - 46.f;
        const QPixmap tramo = escalar(camino);
        while (x < ancho + 20.f) {
            ponerCapa(tramo, x, yCamino, 0.4, 1.f);
            x += tramo.width() - 36.f;
        }
    }

    auto plantar = [&](const QPixmap &imagen, float x, float base, float alto, qreal z) {
        if (imagen.isNull())
            return;
        auto *trozo = addPixmap(QPixmap());
        apoyar(trozo, imagen, x, base, alto);
        trozo->setZValue(z);
    };

    const float puestos[] = { 80.f, 430.f, 820.f, 1180.f, 1560.f, 2860.f, 3320.f, 3680.f };
    for (int i = 0; i < 8 && !arboles.isEmpty(); ++i)
        plantar(arboles.at(i % arboles.size()), puestos[i], piso + 2.f, i < 5 ? 300.f : 250.f, 1.15);

    if (!arco.isNull())
        plantar(arco, hueco0 - 220.f, piso + 2.f, 250.f, 1.3);
    if (nivel->getCapitan() && !ruina.isNull())
        plantar(ruina, nivel->getCapitan()->getX() + 180.f, piso + 2.f, 280.f, 1.2);
    if (!arbolCima.isNull())
        plantar(arbolCima, nivel->getBanderaX() - 10.f, cima + 4.f, 190.f, 2.05);

    for (int i = 0; i < rocas.size(); ++i) {
        const float x = i == 0 ? 560.f : 1280.f;
        plantar(rocas.at(i), x, piso + 2.f, i == 0 ? 120.f : 78.f, 1.35);
    }

    const float helechosX[] = { 260.f, 980.f, 1380.f, 3600.f };
    for (int i = 0; i < 4 && !helechos.isEmpty(); ++i)
        plantar(helechos.at(i % helechos.size()), helechosX[i], piso + 2.f, 110.f, 1.5);

    for (int i = 0; i < arboles.size(); ++i) {
        const QPixmap lejos = arboles.at(i).scaledToHeight(170, Qt::SmoothTransformation);
        ponerCapa(lejos, 40.f + i * 520.f, piso - lejos.height() + 36.f, 0.18, 0.38, 0.f, 0.f, 0.75);
    }
}

void EscenaPenon::moverCapas() {
    const float cam = nivel ? nivel->getCamaraX() : 0.f;
    for (const Capa &capa : capas) {
        if (!capa.dibujo)
            continue;
        float x = capa.x + cam * (1.f - capa.avance);
        if (capa.ciclo > 1.f) {
            float d = std::fmod(tiempo * capa.deriva, capa.ciclo);
            if (d < 0.f)
                d += capa.ciclo;
            x += d;
        }
        capa.dibujo->setPos(x, capa.y);
    }
}

void EscenaPenon::pulsar(int tecla) {
    teclas.insert(tecla);
    if (!nivel || nivel->estaTerminado() || !nivel->jugador())
        return;
    if (tecla == Qt::Key_W || tecla == Qt::Key_Up)
        nivel->jugadorSalta();
    if (tecla == Qt::Key_Shift)
        nivel->jugadorDash();
    if (tecla == Qt::Key_F)
        nivel->jugadorActivaFuria();
    if (tecla == Qt::Key_G) {
        Rocket *rocket = nivel->jugador();
        const float dir = rocket->getDireccion() == 'L' ? -1.f : 1.f;
        nivel->jugadorLanzaGranada(rocket->getCentroX() + dir * 260.f, rocket->getY() + rocket->getAlto() - 4.f);
        granadaMuestra = 0.45f;
    }
}

void EscenaPenon::soltar(int tecla) {
    teclas.remove(tecla);
}

void EscenaPenon::mantener(int tecla) {
    teclas.insert(tecla);
}

void EscenaPenon::apuntar(float, float) {}

void EscenaPenon::avanzar(float dt) {
    if (!nivel)
        return;
    tiempo += dt;
    if (granadaMuestra > 0.f)
        granadaMuestra = qMax(0.f, granadaMuestra - dt);
    if (canonPulso > 0.f)
        canonPulso = qMax(0.f, canonPulso - dt);
    if (avisoTiempo > 0.f)
        avisoTiempo = qMax(0.f, avisoTiempo - dt);
    if (nivel->getCapitan() && nivel->getCapitan()->estaDerrotado())
        edadMuerte += dt;

    Rocket *rocket = nivel->jugador();
    if (rocket && !nivel->estaTerminado()) {
        if (teclas.contains(Qt::Key_A) || teclas.contains(Qt::Key_Left))
            nivel->jugadorMueve('L');
        if (teclas.contains(Qt::Key_D) || teclas.contains(Qt::Key_Right))
            nivel->jugadorMueve('R');
        rocket->fijarAgachado(teclas.contains(Qt::Key_S) || teclas.contains(Qt::Key_Down));
        const float dir = rocket->getDireccion() == 'L' ? -1.f : 1.f;
        if (teclas.contains(Qt::Key_Space))
            nivel->jugadorDispara(rocket->getCentroX() + dir * 480.f, rocket->getY() + rocket->getAlto() * 0.35f);
    }

    QHash<Entidad *, QPointF> canonAntes;
    for (Entidad *entidad : nivel->obtenerEntidades()) {
        if (entidad->clase() != CLASE_PROYECTIL)
            continue;
        auto *bala = static_cast<Proyectil *>(entidad);
        if (!bala->esDeRocket() && bala->esBombeado())
            canonAntes.insert(entidad, QPointF(bala->getCentroX(), bala->getCentroY()));
    }

    juego->actualizar(dt);
    moverCapas();
    sincronizar();

    const std::vector<Entidad *> &vivas = nivel->obtenerEntidades();
    QSet<Entidad *> siguen;
    for (Entidad *entidad : vivas)
        siguen.insert(entidad);
    for (auto marca = canonAntes.cbegin(); marca != canonAntes.cend(); ++marca) {
        if (siguen.contains(marca.key()))
            continue;
        Estallido estallido;
        estallido.item = addPixmap(QPixmap());
        estallido.item->setZValue(5);
        estallido.x = float(marca.value().x());
        estallido.y = float(marca.value().y());
        estallidos.append(estallido);
    }

    for (int i = estallidos.size() - 1; i >= 0; --i) {
        Estallido &estallido = estallidos[i];
        estallido.edad += dt;
        const bool fuera = explosion.isEmpty() || estallido.edad > explosion.size() * 0.09f;
        if (fuera) {
            removeItem(estallido.item);
            delete estallido.item;
            estallidos.removeAt(i);
            continue;
        }
        const QPixmap cuadro = explosion.at(qMin(int(estallido.edad * 11.f), explosion.size() - 1));
        const QPixmap puesto = cuadro.scaledToHeight(150, Qt::SmoothTransformation);
        estallido.item->setPixmap(puesto);
        estallido.item->setPos(estallido.x - puesto.width() / 2.f, estallido.y - puesto.height() / 2.f);
    }

    for (int i = flashes.size() - 1; i >= 0; --i) {
        vidaFlash[i] -= dt;
        if (vidaFlash[i] <= 0.f) {
            removeItem(flashes[i]);
            delete flashes[i];
            flashes.removeAt(i);
            vidaFlash.removeAt(i);
        }
    }
}

QRectF EscenaPenon::rectCamara() const {
    const float x = nivel ? nivel->getCamaraX() : 0.f;
    return QRectF(x, 0, kVistaAncho, kVistaAlto);
}

QString EscenaPenon::textoHud() const {
    return {};
}

QString EscenaPenon::mensajeFinal() const {
    if (!nivel || !nivel->estaTerminado() || !nivel->jugador())
        return {};
    if (nivel->fueGanado())
        return QStringLiteral("Misión cumplida\nLa bandera patriota quedó en el Peñón.");
    if (nivel->jugador()->cayoAlVacio())
        return QStringLiteral("Misión fallida\nCaíste al vacío y te quedaste sin oportunidades.");
    return QStringLiteral("Misión fallida\nEl capitán te derrotó.");
}

bool EscenaPenon::acabo() const {
    return nivel && nivel->estaTerminado();
}

bool EscenaPenon::enFuria() const {
    Rocket *rocket = nivel ? nivel->jugador() : nullptr;
    return rocket && rocket->estaFurioso();
}

bool EscenaPenon::gano() const {
    return nivel && nivel->fueGanado();
}

bool EscenaPenon::miraALaIzquierda(Entidad *entidad) const {
    if (auto *rocket = dynamic_cast<Rocket *>(entidad))
        return rocket->getDireccion() == 'L';
    if (auto *capitan = dynamic_cast<Capitan *>(entidad))
        return capitan->getDireccion() == 'L';
    return false;
}

QPixmap EscenaPenon::cuadroDe(Entidad *entidad) const {
    const QVector<QPixmap> *lista = nullptr;
    int indice = 0;

    if (entidad->clase() == CLASE_RECOGIBLE) {
        const short tipo = static_cast<Recogible *>(entidad)->getTipo();
        if (tipo >= 0 && tipo < iconos.size())
            return iconos.at(tipo);
        return {};
    }

    if (entidad->clase() == CLASE_ROCKET) {
        auto *rocket = static_cast<Rocket *>(entidad);
        const short estado = rocket->estadoVisual();
        if (rocket->getVidas() <= 0 && !rocketMuerte.isEmpty())
            lista = &rocketMuerte;
        else if (rocket->esInvulnerable() && rocket->getSalud() < rocket->getSaludMax() && !rocketDanio.isEmpty())
            lista = &rocketDanio;
        else if (estado == 3)
            lista = &impulso;
        else if (rocket->estaFurioso())
            lista = &furia;
        else if (estado == 2)
            lista = &saltar;
        else if (rocket->estaAgachado() && !agachar.isEmpty())
            lista = &agachar;
        else if (granadaMuestra > 0.f)
            lista = &lanzar;
        else if (rocket->muestraArma())
            lista = &disparar;
        else if (estado == 0)
            lista = espera.isEmpty() ? &caminar : &espera;
        else
            lista = &caminar;
        if (lista == &disparar)
            indice = rocket->cuadroArma();
        else if (rocket->getVidas() <= 0)
            indice = lista->isEmpty() ? 0 : lista->size() - 1;
        else if (estado == 0 && lista != &rocketDanio)
            indice = 0;
        else
            indice = int(tiempo * (estado == 1 ? 8.f : 12.f));
    } else if (entidad->clase() == CLASE_CAPITAN) {
        auto *capitan = static_cast<Capitan *>(entidad);
        const short estado = capitan->estadoVisual();
        const bool camina = std::abs(capitan->getX() - capitanX) > 0.5f;
        const bool enSalto = saltoCapitan > 0.f && (estado == 10 || estado == 11 || estado == 12);
        if (estado == 99)
            lista = &capitanMuerte;
        else if (enSalto)
            lista = &capitanSalto;
        else if (estado == 14)
            lista = &capitanCanon;
        else if (estado == 15)
            lista = &capitanAcosa;
        else if (estado == 16)
            lista = &capitanGiro;
        else if (estado == 17)
            lista = &capitanRepliegue;
        else if (estado == 18)
            lista = &capitanRueda;
        else if (estado == 12)
            lista = &capitanTromba;
        else if (estado == 11 || camina)
            lista = &capitanCamina;
        else
            lista = &capitanEspera;
        if (estado == 99)
            indice = lista->isEmpty() ? 0 : qMin(int(edadMuerte * 8.f), lista->size() - 1);
        else if (estado == 10 && !camina)
            indice = 0;
        else
            indice = int(tiempo * 8.f);
    } else if (entidad->clase() == CLASE_ESTRUCTURA) {
        auto *piezaE = static_cast<Estructura *>(entidad);
        if (piezaE->getTipo() == EST_CANON) {
            lista = &canonCuadros;
            if (piezaE->estaDestruida())
                indice = lista->isEmpty() ? 0 : lista->size() - 1;
            else if (canonPulso > 0.18f)
                indice = qMin(2, qMax(0, lista->size() - 1));
            else if (canonPulso > 0.f)
                indice = qMin(1, qMax(0, lista->size() - 1));
        } else if (piezaE->getTipo() == EST_PLATAFORMA && !losas.isEmpty()) {
            int cual = 0;
            if (entidad->getX() > 2400.f)
                cual = 2;
            else if (entidad->getX() > 2200.f)
                cual = 1;
            return losas.at(cual % losas.size());
        }
    }

    if (!lista || lista->isEmpty())
        return {};
    if (indice < 0)
        indice = 0;
    return lista->at(indice % lista->size());
}

void EscenaPenon::apoyar(QGraphicsPixmapItem *sprite, const QPixmap &cuadro, float centro, float suelo, float alto, float altoFuente, float fraccion) {
    if (!sprite || cuadro.isNull())
        return;
    const float ref = altoFuente > 1.f ? altoFuente : float(qMax(1, cuadro.height()));
    const float factor = alto / ref;
    const QPixmap puesto = cuadro.scaledToHeight(qMax(1, qRound(cuadro.height() * factor)), Qt::SmoothTransformation);
    sprite->setPixmap(puesto);
    sprite->setPos(centro - puesto.width() / 2.f, suelo - float(lineaApoyo(cuadro, fraccion) + 1) * factor);
}

void EscenaPenon::apoyarSuperficie(QGraphicsPixmapItem *sprite, const QPixmap &cuadro, float izquierda, float superficie, float ancho) {
    if (!sprite || cuadro.isNull())
        return;
    const QPixmap puesto = cuadro.scaledToWidth(qMax(1, qRound(ancho)), Qt::SmoothTransformation);
    sprite->setPixmap(puesto);
    const float factor = float(puesto.height()) / float(qMax(1, cuadro.height()));
    sprite->setPos(izquierda, superficie - float(lineaSuperficie(cuadro)) * factor);
}

void EscenaPenon::sincronizar() {
    if (!nivel)
        return;

    std::vector<short> eventos;
    nivel->tomarEventos(eventos);
    Capitan *capitan = nivel->getCapitan();
    if (capitan) {
        const short fase = capitan->getFase();
        if (fase != faseVista) {
            faseVista = fase;
            if (fase == FASE_CANON)
                avisoFase = QStringLiteral("El capitán llama al cañón.");
            else if (fase == FASE_AGRESIVO)
                avisoFase = QStringLiteral("El capitán suelta el sable.");
            avisoTiempo = 3.4f;
        }
    }
    for (short evento : eventos) {
        if (evento == EV_CANON_DISPARA)
            canonPulso = 0.42f;
        else if (evento == EV_CAMBIO_FASE_JEFE && avisoTiempo < 0.2f)
            avisoTiempo = 3.4f;
    }
    if (sonidos) {
        Rocket *rocket = nivel->jugador();
        sonidos->eventos(eventos, rocket && rocket->estaFurioso());
    }

    const std::vector<Entidad *> &lista = nivel->obtenerEntidades();
    QSet<Entidad *> vivas;
    for (Entidad *entidad : lista) {
        vivas.insert(entidad);
        QGraphicsItem *dibujo = piezas.value(entidad, nullptr);
        if (!dibujo) {
            if (entidad->clase() == CLASE_PROYECTIL) {
                auto *bala = static_cast<Proyectil *>(entidad);
                QPixmap icono;
                if (!bala->esDeRocket() && bala->esBombeado()) {
                    if (!balaCanon.isEmpty())
                        icono = balaCanon.first().scaledToHeight(46, Qt::SmoothTransformation);
                    if (icono.isNull())
                        icono = balaBrillante(QColor(88, 78, 68), 40, false);
                }
                else if (bala->esDeRocket() && bala->esBombeado())
                    icono = circulo(QColor(86, 122, 62), 18);
                else if (bala->esDeRocket() && bala->getDanio() > 30.f)
                    icono = balaBrillante(QColor(255, 64, 18), 26, true);
                else if (bala->esDeRocket())
                    icono = balaBrillante(QColor(255, 214, 70), 22, false);
                else
                    icono = balaBrillante(QColor(255, 48, 36), 18, false);
                auto *punto = addPixmap(icono);
                punto->setZValue(4);
                dibujo = punto;
            } else {
                auto *sprite = addPixmap(QPixmap());
                sprite->setZValue(entidad->clase() == CLASE_ESTRUCTURA ? 2.2 : 3.2);
                if (entidad->clase() == CLASE_CAPITAN)
                    sprite->setZValue(3.3);
                dibujo = sprite;
            }
            piezas.insert(entidad, dibujo);
        }

        if (entidad->clase() == CLASE_PROYECTIL) {
            if (auto *punto = dynamic_cast<QGraphicsPixmapItem *>(dibujo)) {
                const QSize s = punto->pixmap().size();
                dibujo->setPos(entidad->getCentroX() - s.width() / 2.0, entidad->getCentroY() - s.height() / 2.0);
            } else {
                dibujo->setPos(entidad->getX(), entidad->getY());
            }
            auto *bala = static_cast<Proyectil *>(entidad);
            if (!bala->esDeRocket() && bala->esBombeado()) {
                auto *aviso = avisos.value(entidad, nullptr);
                if (!aviso) {
                    aviso = addEllipse(-48, -12, 96, 24, QPen(QColor(255, 140, 48), 3), QBrush(QColor(255, 90, 24, 150)));
                    aviso->setZValue(3.6);
                    avisos.insert(entidad, aviso);
                }
                aviso->setPos(bala->getDestinoX(), nivel->getSuelo() - 4.f);
            }
        } else if (auto *sprite = dynamic_cast<QGraphicsPixmapItem *>(dibujo)) {
            QPixmap cuadro = cuadroDe(entidad);
            if (cuadro.isNull())
                continue;
            const bool capitan = entidad->clase() == CLASE_CAPITAN;
            const bool capitanIzquierda = capitan && miraALaIzquierda(entidad);
            if (miraALaIzquierda(entidad) && !capitan)
                cuadro = voltear(cuadro);
            if (entidad->clase() == CLASE_RECOGIBLE) {
                auto *reco = static_cast<Recogible *>(entidad);
                if (!reco->estaDisponible()) {
                    sprite->setVisible(false);
                    continue;
                }
                sprite->setVisible(true);
                const QPixmap puesto = cuadro.scaledToHeight(58, Qt::SmoothTransformation);
                const float bob = std::sin(tiempo * 3.2f + entidad->getX() * 0.015f) * 6.f;
                sprite->setPixmap(puesto);
                sprite->setPos(entidad->getCentroX() - puesto.width() / 2.f,
                               entidad->getY() + entidad->getAlto() - puesto.height() + bob);
                sprite->setZValue(2.8);
                continue;
            }
            if (entidad->clase() == CLASE_ESTRUCTURA && static_cast<Estructura *>(entidad)->getTipo() == EST_PLATAFORMA) {
                apoyarSuperficie(sprite, cuadro, entidad->getX() - 14.f, entidad->getY(), entidad->getAncho() + 28.f);
            } else {
                float alto = entidad->getAlto();
                float fuente = 0.f;
                float fraccion = 0.55f;
                if (entidad->clase() == CLASE_ROCKET) {
                    alto = 118.f;
                    fuente = caminar.isEmpty() ? 0.f : float(caminar.first().height());
                } else if (capitan) {
                    alto = 150.f;
                    fuente = capitanEspera.isEmpty() ? 0.f : float(capitanEspera.first().height());
                    fraccion = 0.08f;
                    const float ref = fuente > 1.f ? fuente : float(qMax(1, cuadro.height()));
                    const float factor = alto / ref;
                    QPixmap puesto = cuadro.scaledToHeight(qMax(1, qRound(cuadro.height() * factor)), Qt::SmoothTransformation);
                    const float linea = float(lineaApoyo(cuadro, fraccion));
                    if (capitanIzquierda)
                        puesto = voltear(puesto);
                    sprite->setPixmap(puesto);
                    sprite->setPos(entidad->getCentroX() - puesto.width() / 2.f, entidad->getY() + entidad->getAlto() - (linea + 1.f) * factor);
                    sprite->setOpacity(1.0);
                    continue;
                } else if (entidad->clase() == CLASE_ESTRUCTURA) {
                    alto = 112.f;
                }
                apoyar(sprite, cuadro, entidad->getCentroX(), entidad->getY() + entidad->getAlto(), alto, fuente, fraccion);
            }
            if (auto *rocket = dynamic_cast<Rocket *>(entidad))
                sprite->setOpacity(!rocket->esInvulnerable() || std::fmod(tiempo, 0.24f) < 0.12f ? 1.0 : 0.35);
            else
                sprite->setOpacity(1.0);
        }
    }

    const auto llaves = piezas.keys();
    for (Entidad *entidad : llaves) {
        if (vivas.contains(entidad))
            continue;
        QGraphicsItem *dibujo = piezas.take(entidad);
        if (dibujo->zValue() >= 4.f) {
            const QPointF pos = dibujo->pos();
            auto *nube = addEllipse(pos.x() - 6.f, pos.y() - 6.f, 16, 16, QPen(Qt::NoPen), QBrush(QColor(244, 228, 176, 210)));
            nube->setZValue(5);
            flashes.append(nube);
            vidaFlash.append(0.12f);
        }
        removeItem(dibujo);
        delete dibujo;
    }
    const auto avisosViejos = avisos.keys();
    for (Entidad *entidad : avisosViejos) {
        if (vivas.contains(entidad))
            continue;
        QGraphicsEllipseItem *aviso = avisos.take(entidad);
        removeItem(aviso);
        delete aviso;
    }

    if (!bandera) {
        bandera = addPixmap(QPixmap());
        bandera->setZValue(2.4);
    }
    if (!banderaCuadros.isEmpty()) {
        const int n = banderaCuadros.size();
        int frame = 0;
        if (capitan && capitan->estaDerrotado())
            frame = int(tiempo * 4.f) % n;
        const QPixmap cuadro = banderaCuadros.at(frame);
        const QImage tela = cuadro.toImage();
        int posteX = 0;
        int posteY = tela.height() - 1;
        for (int x = 0; x < tela.width(); ++x) {
            int cuenta = 0;
            int bajo = -1;
            for (int y = 0; y < tela.height(); ++y) {
                if (qAlpha(tela.pixel(x, y)) <= 24)
                    continue;
                ++cuenta;
                bajo = y;
            }
            if (cuenta > 6) {
                posteX = x;
                posteY = bajo;
                break;
            }
        }
        const float alto = 168.f;
        const float factor = alto / float(qMax(1, cuadro.height()));
        const QPixmap puesto = cuadro.scaledToHeight(qRound(alto), Qt::SmoothTransformation);
        const float suelo = nivel->getBanderaY() + 32.f;
        bandera->setPixmap(puesto);
        bandera->setPos(nivel->getBanderaX() - posteX * factor, suelo - (posteY + 1.f) * factor);
    }

    if (!meta) {
        meta = addEllipse(-48, -9, 96, 18, QPen(QColor(226, 177, 90), 2), QBrush(QColor(226, 177, 90, 45)));
        meta->setZValue(2.16);
    }
    const bool mostrarMeta = capitan && capitan->estaDerrotado() && !nivel->estaBanderaPuesta();
    meta->setVisible(mostrarMeta);
    if (mostrarMeta) {
        meta->setPos(nivel->getBanderaX(), nivel->getBanderaY() + 24.f);
        meta->setOpacity(0.4 + 0.45 * (0.5 + 0.5 * std::sin(tiempo * 5.f)));
    }

    if (!rafaga) {
        rafaga = addPixmap(QPixmap());
        rafaga->setZValue(3.5);
        rafaga->hide();
    }
    if (capitan && capitan->trombaActiva() && !viento.isEmpty()) {
        const int frame = int(tiempo * 12.f) % viento.size();
        QPixmap cuadro = viento.at(frame);
        const float dir = capitan->getDireccion() == 'L' ? -1.f : 1.f;
        if (dir < 0.f)
            cuadro = voltear(cuadro);
        const float ancho = qBound(90.f, capitan->radioTromba() * 1.3f, 280.f);
        const QPixmap puesto = cuadro.scaledToWidth(qRound(ancho), Qt::SmoothTransformation);
        rafaga->setPixmap(puesto);
        rafaga->setPos(capitan->getCentroX() + dir * puesto.width() * 0.15f - puesto.width() / 2.f,
                       capitan->getY() + capitan->getAlto() - puesto.height());
        rafaga->show();
    } else {
        rafaga->hide();
    }

    if (!tajo) {
        tajo = addPixmap(tajoCuadro);
        tajo->setZValue(3.7);
        tajo->hide();
    }
    if (capitan && capitan->muestraSable() && !tajoCuadro.isNull()) {
        QPixmap cuadro = tajoCuadro;
        float cx = capitan->getCentroX();
        float cy = capitan->getCentroY() - 18.f;
        if (capitan->giratorioActivo()) {
            capitan->posicionGiratorio(cx, cy);
        } else {
            const float dir = capitan->getDireccion() == 'L' ? -1.f : 1.f;
            cx += dir * 46.f;
            if (dir < 0.f)
                cuadro = voltear(cuadro);
        }
        tajo->setPixmap(cuadro);
        tajo->setPos(cx - cuadro.width() / 2.f, cy - cuadro.height() / 2.f);
        tajo->show();
    } else {
        tajo->hide();
    }

    if (capitan) {
        if (capitanY <= 1.f)
            capitanY = capitan->getY();
        else if (std::fabs(capitan->getY() - capitanY) > 8.f)
            saltoCapitan = 0.34f;
        else if (saltoCapitan > 0.f)
            saltoCapitan = qMax(0.f, saltoCapitan - 0.016f);
        capitanX = capitan->getX();
        capitanY = capitan->getY();
    }
    dibujarHud();
}

void EscenaPenon::dibujarHud() {
    if (!nivel || !nivel->jugador())
        return;
    Rocket *rocket = nivel->jugador();
    const float camara = nivel->getCamaraX();
    if (!piezasHud.vidas.isNull()) {
        const QImage lienzo = componerMarcador(piezasHud, rocket->getVidas(),
            rocket->getSaludMax() > 0.f ? rocket->getSalud() / rocket->getSaludMax() : 0.f,
            rocket->getMunicion(), rocket->getGranadas(), rocket->getBarraFuria());
        if (!lienzo.isNull()) {
            if (!marcador) {
                marcador = addPixmap(QPixmap());
                marcador->setZValue(40);
            }
            marcador->setPixmap(QPixmap::fromImage(lienzo));
            marcador->setPos(camara + 52.f, 42.f);
        }
    }

    Capitan *capitan = nivel->getCapitan();
    if (!capitan)
        return;
    const float vida = capitan->estaDerrotado() ? 0.f : capitan->getVida();
    const float vidaMax = capitan->getVidaMax() > 0.f ? capitan->getVidaMax() : 1.f;
    const float fraccion = qBound(0.f, vida / vidaMax, 1.f);
    QPixmap jefe = marcoVida.isNull()
                       ? QPixmap(384, 128)
                       : marcoVida.scaledToHeight(128, Qt::SmoothTransformation);
    if (marcoVida.isNull())
        jefe.fill(QColor(22, 32, 24));
    const float escala = marcoVida.isNull() ? 1.f : float(jefe.height()) / float(marcoVida.height());
    QPainter pj(&jefe);
    const QRect barra(qRound(396.f * escala), qRound(392.f * escala), qRound(1048.f * escala), qRound(56.f * escala));
    const int vacio = qRound(barra.width() * (1.f - fraccion));
    if (vacio > 0) {
        pj.setPen(Qt::NoPen);
        pj.setBrush(QColor(8, 22, 58));
        pj.drawRect(barra.x() + barra.width() - vacio, barra.y(), vacio, barra.height());
    }
    const QRect caja(qRound(84.f * escala), qRound(328.f * escala), qRound(210.f * escala), qRound(150.f * escala));
    const QString texto = QString::number(qRound(fraccion * 100.f)) + QStringLiteral("%");
    QFont fuente(QStringLiteral("Georgia"));
    fuente.setBold(true);
    int pixeles = qMax(8, caja.height());
    while (pixeles > 8) {
        fuente.setPixelSize(pixeles);
        const QFontMetrics medida(fuente);
        if (medida.horizontalAdvance(QStringLiteral("100%")) <= caja.width() - 2
            && medida.height() <= caja.height() - 2)
            break;
        --pixeles;
    }
    pj.setFont(fuente);
    pj.setPen(QColor(8, 16, 32));
    pj.drawText(caja.translated(1, 1), Qt::AlignCenter, texto);
    pj.setPen(QColor(246, 241, 228));
    pj.drawText(caja, Qt::AlignCenter, texto);
    pj.end();
    if (!marcadorJefe) {
        marcadorJefe = addPixmap(QPixmap());
        marcadorJefe->setZValue(40);
    }
    marcadorJefe->setPixmap(jefe);
    marcadorJefe->setPos(camara + kVistaAncho - jefe.width() - 28.f, 28.f);
}
