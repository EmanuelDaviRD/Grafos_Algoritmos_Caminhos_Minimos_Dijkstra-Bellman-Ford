#include <gtk/gtk.h>
#include <math.h>
#include <float.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "GPS.H"

#define MIN_ZOOM 0.5
#define MAX_ZOOM 40.0
#define MAX_NOS  4096
#define SIDEBAR_WIDTH 315

typedef enum {
    MODO_CARRO = 0,
    MODO_BICICLETA = 1,
    MODO_A_PE = 2
} ModoTransporte;

typedef struct {
    Grafo* mapa;
    double coordX[MAX_NOS];
    double coordY[MAX_NOS];

    int origemId;
    int destinoId;
    int hoverId;
    int caminho[MAX_NOS];
    int tamCaminho;
    float distanciaTotal;

    ModoTransporte modo;
    double distanciaPercorrida;
    double multiplicadorSim;
    gboolean simulando;
    guint simTimerId;

    int fontSizeRota;
    GtkCssProvider* fontCssProvider;

    double zoom;
    double panX;
    double panY;
    double mouseX;
    double mouseY;
    double dragStartX;
    double dragStartY;
    double panStartX;
    double panStartY;
    gboolean dragging;

    GtkWidget* win;
    GtkWidget* drawingArea;
    GtkWidget* dropOrigem;
    GtkWidget* dropDestino;
    GtkWidget* lblDistancia;
    GtkWidget* lblTempo;
    GtkWidget* lblParadas;
    GtkWidget* lblAndado;
    GtkWidget* lblRestante;
    GtkWidget* progressBar;
    GtkWidget* btnSimular;
    GtkWidget* lblRota;
    GtkWidget* lblFontZoom;
    GtkWidget* lblZoom;
    GtkWidget* lblStatus;
} AppData;

const char* CAPITAIS[] = {
    "Rio Branco - AC", "Manaus - AM", "Boa Vista - RR", "Porto Velho - RO",
    "Belem - PA", "Macapa - AP", "Palmas - TO", "Sao Luis - MA",
    "Teresina - PI", "Fortaleza - CE", "Natal - RN", "Joao Pessoa - PB",
    "Recife - PE", "Maceio - AL", "Aracaju - SE", "Salvador - BA",
    "Cuiaba - MT", "Campo Grande - MS", "Goiania - GO", "Brasilia - DF",
    "Belo Horizonte - MG", "Vitoria - ES", "Rio de Janeiro - RJ",
    "Sao Paulo - SP", "Curitiba - PR", "Florianopolis - SC", "Porto Alegre - RS"
};

void trim_nome_cidade(char* s) {
    if (!s) return;
    size_t len = strlen(s);
    while (len > 0 && (s[len - 1] == '\n' || s[len - 1] == '\r' || s[len - 1] == ' ' || s[len - 1] == '\t')) {
        s[--len] = '\0';
    }
    size_t start = 0;
    while (s[start] == ' ' || s[start] == '\t') {
        start++;
    }
    if (start > 0) {
        memmove(s, s + start, strlen(s + start) + 1);
    }
}

int buscar_indice_cidade_gui(Grafo* g, const char* nome) {
    if (!g || !nome) return -1;
    for (int i = 0; i < g->numCidades; i++) {
        char copia[TAM_NOME];
        snprintf(copia, sizeof(copia), "%s", g->cidades[i].nome);
        trim_nome_cidade(copia);
        if (strcmp(copia, nome) == 0) {
            return i;
        }
    }
    return -1;
}

gboolean existe_aresta_gui(Grafo* g, int u, int v) {
    if (!g || u < 0 || u >= g->numCidades || v < 0 || v >= g->numCidades) {
        return FALSE;
    }
    Aresta* a = g->cidades[u].listaAdj;
    while (a != NULL) {
        if (a->destino == v) return TRUE;
        a = a->prox;
    }
    return FALSE;
}

void conectar_malha_capitais_gui(Grafo* g) {
    if (!g || g->numCidades < 2) return;

    struct {
        const char* orig;
        const char* dest;
        float km;
    } ligacoes[] = {
        {"Rio Branco - AC", "Porto Velho - RO", 540.0f},
        {"Porto Velho - RO", "Manaus - AM", 900.0f},
        {"Manaus - AM", "Boa Vista - RR", 785.0f},
        {"Manaus - AM", "Belem - PA", 1650.0f},
        {"Belem - PA", "Macapa - AP", 600.0f},
        {"Belem - PA", "Sao Luis - MA", 580.0f},
        {"Sao Luis - MA", "Teresina - PI", 445.0f},
        {"Teresina - PI", "Fortaleza - CE", 635.0f},
        {"Fortaleza - CE", "Natal - RN", 535.0f},
        {"Natal - RN", "Joao Pessoa - PB", 185.0f},
        {"Joao Pessoa - PB", "Recife - PE", 120.0f},
        {"Recife - PE", "Maceio - AL", 265.0f},
        {"Maceio - AL", "Aracaju - SE", 295.0f},
        {"Aracaju - SE", "Salvador - BA", 355.0f},
        {"Belem - PA", "Palmas - TO", 1280.0f},
        {"Palmas - TO", "Teresina - PI", 1400.0f},
        {"Palmas - TO", "Goiania - GO", 860.0f},
        {"Palmas - TO", "Brasilia - DF", 820.0f},
        {"Palmas - TO", "Belo Horizonte - MG", 1370.0f},
        {"Porto Velho - RO", "Cuiaba - MT", 1450.0f},
        {"Cuiaba - MT", "Campo Grande - MS", 710.0f},
        {"Cuiaba - MT", "Brasilia - DF", 1130.0f},
        {"Campo Grande - MS", "Brasilia - DF", 890.0f},
        {"Campo Grande - MS", "Sao Paulo - SP", 1010.0f},
        {"Campo Grande - MS", "Curitiba - PR", 990.0f},
        {"Brasilia - DF", "Goiania - GO", 210.0f},
        {"Brasilia - DF", "Belo Horizonte - MG", 905.0f},
        {"Brasilia - DF", "Sao Paulo - SP", 925.0f},
        {"Goiania - GO", "Belo Horizonte - MG", 740.0f},
        {"Salvador - BA", "Belo Horizonte - MG", 1370.0f},
        {"Salvador - BA", "Vitoria - ES", 1200.0f},
        {"Belo Horizonte - MG", "Vitoria - ES", 525.0f},
        {"Belo Horizonte - MG", "Rio de Janeiro - RJ", 435.0f},
        {"Belo Horizonte - MG", "Sao Paulo - SP", 585.0f},
        {"Vitoria - ES", "Rio de Janeiro - RJ", 520.0f},
        {"Rio de Janeiro - RJ", "Sao Paulo - SP", 430.0f},
        {"Sao Paulo - SP", "Curitiba - PR", 410.0f},
        {"Curitiba - PR", "Florianopolis - SC", 300.0f},
        {"Florianopolis - SC", "Porto Alegre - RS", 460.0f},
        {"Teresina - PI", "Salvador - BA", 1170.0f},
        {"Fortaleza - CE", "Recife - PE", 800.0f},
        {"Recife - PE", "Salvador - BA", 840.0f}
    };

    int qtd = (int)(sizeof(ligacoes) / sizeof(ligacoes[0]));
    for (int i = 0; i < qtd; i++) {
        int u = buscar_indice_cidade_gui(g, ligacoes[i].orig);
        int v = buscar_indice_cidade_gui(g, ligacoes[i].dest);
        if (u >= 0 && v >= 0 && u != v) {
            if (!existe_aresta_gui(g, u, v) || !existe_aresta_gui(g, v, u)) {
                cadastrarEstrada(g, u, v, ligacoes[i].km, 0);
            }
        }
    }
}

void inicializar_coordenadas_mapa(AppData* app) {
    if (!app->mapa) return;
    int n = app->mapa->numCidades;
    if (n > MAX_NOS) n = MAX_NOS;

    gboolean temCoord[MAX_NOS] = {FALSE};
    int qtdComCoord = 0;

    for (int i = 0; i < n; i++) {
        char* sep = strchr(app->mapa->cidades[i].nome, ';');
        if (sep != NULL) {
            double cx = 0.0, cy = 0.0;
            if (sscanf(sep + 1, "%lf;%lf", &cx, &cy) == 2) {
                app->coordX[i] = cx;
                app->coordY[i] = cy;
                temCoord[i] = TRUE;
                qtdComCoord++;
            }
            *sep = '\0';
        }
    }

    for (int i = 0; i < n; i++) {
        if (!temCoord[i]) {
            double angulo = i * 2.39996;
            double raio = 0.08 + 0.24 * sqrt((double)(i + 1) / (double)(n > 0 ? n : 1));
            app->coordX[i] = 0.50 + raio * cos(angulo);
            app->coordY[i] = 0.50 + raio * sin(angulo) * 1.15;
        }
    }

    if (qtdComCoord == 0 && n > 1) {
        double dispX[MAX_NOS];
        double dispY[MAX_NOS];
        double area = 0.22;
        double k = sqrt(area / (double)n);

        for (int iter = 0; iter < 140; iter++) {
            double temp = 0.06 * (1.0 - (double)iter / 140.0);
            for (int i = 0; i < n; i++) {
                dispX[i] = 0.0;
                dispY[i] = 0.0;
            }

            for (int i = 0; i < n; i++) {
                for (int j = i + 1; j < n; j++) {
                    double dx = app->coordX[i] - app->coordX[j];
                    double dy = app->coordY[i] - app->coordY[j];
                    double dist = hypot(dx, dy);
                    if (dist < 0.0005) dist = 0.0005;
                    double rep = (k * k) / dist;
                    double fx = (dx / dist) * rep;
                    double fy = (dy / dist) * rep;
                    dispX[i] += fx; dispY[i] += fy;
                    dispX[j] -= fx; dispY[j] -= fy;
                }
            }

            for (int u = 0; u < n; u++) {
                Aresta* a = app->mapa->cidades[u].listaAdj;
                while (a != NULL) {
                    int v = a->destino;
                    if (u < v && v < n) {
                        double dx = app->coordX[u] - app->coordX[v];
                        double dy = app->coordY[u] - app->coordY[v];
                        double dist = hypot(dx, dy);
                        if (dist < 0.0005) dist = 0.0005;
                        double atr = (dist * dist) / k;
                        double fx = (dx / dist) * atr;
                        double fy = (dy / dist) * atr;
                        dispX[u] -= fx; dispY[u] -= fy;
                        dispX[v] += fx; dispY[v] += fy;
                    }
                    a = a->prox;
                }
            }

            for (int i = 0; i < n; i++) {
                double d = hypot(dispX[i], dispY[i]);
                if (d > 0.0) {
                    double passo = d < temp ? d : temp;
                    app->coordX[i] += (dispX[i] / d) * passo;
                    app->coordY[i] += (dispY[i] / d) * passo;
                }
                if (app->coordX[i] < 0.16) app->coordX[i] = 0.16;
                if (app->coordX[i] > 0.82) app->coordX[i] = 0.82;
                if (app->coordY[i] < 0.10) app->coordY[i] = 0.10;
                if (app->coordY[i] > 0.86) app->coordY[i] = 0.86;
            }
        }
    }
}

float gui_obter_menor_caminho(Grafo* g, int origem, int destino, int* caminho, int* tamCaminho) {
    *tamCaminho = 0;
    if (!g || origem < 0 || origem >= g->numCidades || destino < 0 || destino >= g->numCidades) {
        return -1.0f;
    }

    if (origem == destino) {
        caminho[0] = origem;
        *tamCaminho = 1;
        return 0.0f;
    }

    int n = g->numCidades;
    float* dist = malloc((size_t)n * sizeof(float));
    int* anterior = malloc((size_t)n * sizeof(int));
    int* visitado = malloc((size_t)n * sizeof(int));

    if (!dist || !anterior || !visitado) {
        free(dist);
        free(anterior);
        free(visitado);
        return -1.0f;
    }

    for (int i = 0; i < n; i++) {
        dist[i] = FLT_MAX;
        anterior[i] = -1;
        visitado[i] = 0;
    }

    dist[origem] = 0.0f;

    for (int count = 0; count < n; count++) {
        int u = -1;
        float menorDist = FLT_MAX;

        for (int i = 0; i < n; i++) {
            if (!visitado[i] && dist[i] < menorDist) {
                menorDist = dist[i];
                u = i;
            }
        }

        if (u == -1) break;
        visitado[u] = 1;

        Aresta* adj = g->cidades[u].listaAdj;
        while (adj != NULL) {
            int v = adj->destino;
            if (v >= 0 && v < n && !visitado[v] && dist[u] != FLT_MAX &&
                adj->distancia >= 0.0f && dist[u] + adj->distancia < dist[v]) {
                dist[v] = dist[u] + adj->distancia;
                anterior[v] = u;
            }
            adj = adj->prox;
        }
    }

    float resultado = -1.0f;
    if (dist[destino] != FLT_MAX) {
        resultado = dist[destino];
        int* pilha = malloc((size_t)n * sizeof(int));
        if (pilha != NULL) {
            int count = 0;
            int atual = destino;
            while (atual != -1 && count < n) {
                pilha[count++] = atual;
                atual = anterior[atual];
            }
            for (int i = count - 1; i >= 0 && *tamCaminho < MAX_NOS; i--) {
                caminho[(*tamCaminho)++] = pilha[i];
            }
            free(pilha);
        }
    }

    free(dist);
    free(anterior);
    free(visitado);
    return resultado;
}

double obter_velocidade_kmh(ModoTransporte modo) {
    switch (modo) {
        case MODO_BICICLETA: return 20.0;
        case MODO_A_PE:      return 5.0;
        case MODO_CARRO:
        default:             return 80.0;
    }
}

gboolean is_capital(const char* nome) {
    int total = (int)(sizeof(CAPITAIS) / sizeof(CAPITAIS[0]));
    for (int i = 0; i < total; i++) {
        if (strcmp(nome, CAPITAIS[i]) == 0) return TRUE;
    }
    return FALSE;
}

void obter_dimensoes_mapa(AppData* app, double* outW, double* outH) {
    double w = (double)gtk_widget_get_width(app->drawingArea);
    double h = (double)gtk_widget_get_height(app->drawingArea);
    if (w <= 10.0 && app->win) {
        int winW = gtk_widget_get_width(app->win);
        w = (winW > SIDEBAR_WIDTH + 100) ? (double)(winW - SIDEBAR_WIDTH) : 1000.0;
    }
    if (h <= 10.0 && app->win) {
        int winH = gtk_widget_get_height(app->win);
        h = (winH > 100) ? (double)winH : 780.0;
    }
    if (w <= 10.0) w = 1000.0;
    if (h <= 10.0) h = 780.0;
    *outW = w;
    *outH = h;
}

void city_to_screen(AppData* app, double normX, double normY, double w, double h, double* sx, double* sy) {
    double mapCenterX = w * 0.50;
    double mapCenterY = h * 0.50;
    double baseX = normX * w;
    double baseY = normY * h;
    *sx = mapCenterX + (baseX - mapCenterX) * app->zoom + app->panX;
    *sy = mapCenterY + (baseY - mapCenterY) * app->zoom + app->panY;
}

void atualizar_label_zoom(AppData* app) {
    if (!app->lblZoom) return;
    char buf[32];
    snprintf(buf, sizeof(buf), "Zoom: %.0f%%", app->zoom * 100.0);
    gtk_label_set_text(GTK_LABEL(app->lblZoom), buf);
}

void aplicar_zoom_no_ponto(AppData* app, double novoZoom, double anchorX, double anchorY) {
    if (novoZoom < MIN_ZOOM) novoZoom = MIN_ZOOM;
    if (novoZoom > MAX_ZOOM) novoZoom = MAX_ZOOM;

    double w = 0.0, h = 0.0;
    obter_dimensoes_mapa(app, &w, &h);
    if (w > 0.0 && h > 0.0 && app->zoom > 0.0) {
        double mapCenterX = w * 0.50;
        double mapCenterY = h * 0.50;
        double fator = novoZoom / app->zoom;
        app->panX = anchorX - mapCenterX - (anchorX - mapCenterX - app->panX) * fator;
        app->panY = anchorY - mapCenterY - (anchorY - mapCenterY - app->panY) * fator;
    }

    app->zoom = novoZoom;
    atualizar_label_zoom(app);
    if (app->drawingArea) {
        gtk_widget_queue_draw(app->drawingArea);
    }
}

float obter_distancia_segmento(Grafo* g, int u, int v) {
    if (!g || u < 0 || u >= g->numCidades || v < 0 || v >= g->numCidades) return 0.0f;
    Aresta* a = g->cidades[u].listaAdj;
    while (a != NULL) {
        if (a->destino == v) return a->distancia;
        a = a->prox;
    }
    return 0.0f;
}

gboolean edge_in_path(AppData* app, int u, int v) {
    for (int i = 0; i < app->tamCaminho - 1; i++) {
        int a = app->caminho[i];
        int b = app->caminho[i + 1];
        if ((a == u && b == v) || (a == v && b == u)) return TRUE;
    }
    return FALSE;
}

gboolean node_in_path(AppData* app, int id) {
    for (int i = 0; i < app->tamCaminho; i++) {
        if (app->caminho[i] == id) return TRUE;
    }
    return FALSE;
}

void draw_rounded_rect(cairo_t* cr, double x, double y, double w, double h, double r) {
    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r, r, -G_PI / 2.0, 0);
    cairo_arc(cr, x + w - r, y + h - r, r, 0, G_PI / 2.0);
    cairo_arc(cr, x + r, y + h - r, r, G_PI / 2.0, G_PI);
    cairo_arc(cr, x + r, y + r, r, G_PI, 3.0 * G_PI / 2.0);
    cairo_close_path(cr);
}

void draw_rotulo_cidade(cairo_t* cr, const char* nome, double sx, double sy, double radius,
                        int width, gboolean isOrig, gboolean isDest, gboolean isHover,
                        gboolean inPath, gboolean cap, double zoom) {
    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL,
        (isOrig || isDest || isHover || cap || inPath) ? CAIRO_FONT_WEIGHT_BOLD : CAIRO_FONT_WEIGHT_NORMAL);

    double fsize = (isOrig || isDest || isHover) ? 12.5 : (cap ? 11.5 : 10.5);
    if (zoom >= 8.0) fsize += 1.5;
    cairo_set_font_size(cr, fsize);

    cairo_text_extents_t ext;
    cairo_text_extents(cr, nome, &ext);

    double lx = sx + radius + 7.0;
    double ly = sy + ext.height * 0.35;

    if (lx + ext.width > width - 16.0) {
        lx = sx - radius - 7.0 - ext.width;
    }
    if (lx < 12.0) {
        lx = 12.0;
    }

    cairo_set_source_rgba(cr, 0.02, 0.03, 0.05, 0.96);
    cairo_move_to(cr, lx + 1.5, ly + 1.5);
    cairo_show_text(cr, nome);

    if (isOrig) cairo_set_source_rgb(cr, 0.25, 0.90, 0.65);
    else if (isDest) cairo_set_source_rgb(cr, 1.00, 0.52, 0.52);
    else if (inPath) cairo_set_source_rgb(cr, 0.65, 0.85, 1.00);
    else if (cap) cairo_set_source_rgb(cr, 0.94, 0.96, 1.00);
    else cairo_set_source_rgb(cr, 0.75, 0.81, 0.89);

    cairo_move_to(cr, lx, ly);
    cairo_show_text(cr, nome);
}

void atualizar_fonte_lateral(AppData* app) {
    if (!app->fontCssProvider) return;
    char css[256];
    snprintf(css, sizeof(css),
             ".route-text { color: #f3f4f6; font-size: %dpx; font-weight: 500; line-height: 1.55; }",
             app->fontSizeRota);
    gtk_css_provider_load_from_string(app->fontCssProvider, css);

    if (app->lblFontZoom) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%dpx", app->fontSizeRota);
        gtk_label_set_text(GTK_LABEL(app->lblFontZoom), buf);
    }
}

void on_font_aumentar(GtkButton* btn, gpointer user_data) {
    (void)btn;
    AppData* app = (AppData*)user_data;
    if (app->fontSizeRota < 26) {
        app->fontSizeRota += 2;
        atualizar_fonte_lateral(app);
    }
}

void on_font_diminuir(GtkButton* btn, gpointer user_data) {
    (void)btn;
    AppData* app = (AppData*)user_data;
    if (app->fontSizeRota > 14) {
        app->fontSizeRota -= 2;
        atualizar_fonte_lateral(app);
    }
}

void configurar_dropdown_busca(GtkWidget* dropdown) {
    GtkExpression* expr = gtk_property_expression_new(GTK_TYPE_STRING_OBJECT, NULL, "string");
    gtk_drop_down_set_expression(GTK_DROP_DOWN(dropdown), expr);
    gtk_expression_unref(expr);

    gtk_drop_down_set_enable_search(GTK_DROP_DOWN(dropdown), TRUE);
#if GTK_CHECK_VERSION(4, 12, 0)
    gtk_drop_down_set_search_match_mode(GTK_DROP_DOWN(dropdown), GTK_STRING_FILTER_MATCH_MODE_SUBSTRING);
#endif
}

void atualizar_painel_progresso(AppData* app) {
    char bufAndado[64];
    char bufRestante[64];

    if (app->distanciaTotal <= 0.0f || app->tamCaminho < 2) {
        gtk_label_set_text(GTK_LABEL(app->lblAndado), "0,0 km");
        gtk_label_set_text(GTK_LABEL(app->lblRestante), "-- km");
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(app->progressBar), 0.0);
        return;
    }

    if (app->distanciaPercorrida < 0.0) app->distanciaPercorrida = 0.0;
    if (app->distanciaPercorrida > (double)app->distanciaTotal) {
        app->distanciaPercorrida = (double)app->distanciaTotal;
    }

    double restante = (double)app->distanciaTotal - app->distanciaPercorrida;
    if (restante < 0.0) restante = 0.0;

    double frac = app->distanciaPercorrida / (double)app->distanciaTotal;
    if (frac > 1.0) frac = 1.0;

    snprintf(bufAndado, sizeof(bufAndado), "%.1f km (%.0f%%)", app->distanciaPercorrida, frac * 100.0);
    snprintf(bufRestante, sizeof(bufRestante), "%.1f km", restante);

    gtk_label_set_text(GTK_LABEL(app->lblAndado), bufAndado);
    gtk_label_set_text(GTK_LABEL(app->lblRestante), bufRestante);
    gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(app->progressBar), frac);
}

void parar_simulacao(AppData* app) {
    if (app->simTimerId != 0) {
        g_source_remove(app->simTimerId);
        app->simTimerId = 0;
    }
    app->simulando = FALSE;
    if (app->btnSimular) {
        gtk_button_set_label(GTK_BUTTON(app->btnSimular), "Iniciar Simulacao");
    }
}

void atualizar_tempo_estimado(AppData* app) {
    if (app->distanciaTotal < 0.0f || app->tamCaminho <= 0) {
        gtk_label_set_text(GTK_LABEL(app->lblTempo), "--");
        return;
    }

    double vel = obter_velocidade_kmh(app->modo);
    double horasTotais = (double)app->distanciaTotal / vel;
    int dias = (int)(horasTotais / 24.0);
    int horas = (int)fmod(horasTotais, 24.0);
    int minutos = (int)round((horasTotais - floor(horasTotais)) * 60.0);
    if (minutos == 60) {
        horas++;
        minutos = 0;
        if (horas == 24) { dias++; horas = 0; }
    }

    char bufTempo[64];
    if (dias > 0)
        snprintf(bufTempo, sizeof(bufTempo), "%dd %dh %02dm", dias, horas, minutos);
    else if (horas > 0)
        snprintf(bufTempo, sizeof(bufTempo), "%dh %02dmin", horas, minutos);
    else
        snprintf(bufTempo, sizeof(bufTempo), "%d min", minutos);

    gtk_label_set_text(GTK_LABEL(app->lblTempo), bufTempo);
}

void recalcular_rota(AppData* app) {
    char bufDist[64];
    char bufParadas[64];

    parar_simulacao(app);
    app->distanciaPercorrida = 0.0;
    atualizar_label_zoom(app);

    if (!app->mapa || app->origemId < 0 || app->destinoId < 0) return;

    app->distanciaTotal = gui_obter_menor_caminho(
        app->mapa, app->origemId, app->destinoId,
        app->caminho, &app->tamCaminho
    );

    if (app->distanciaTotal < 0.0f || app->tamCaminho <= 0) {
        gtk_label_set_text(GTK_LABEL(app->lblDistancia), "-- km");
        gtk_label_set_text(GTK_LABEL(app->lblTempo), "--");
        gtk_label_set_text(GTK_LABEL(app->lblParadas), "0");
        gtk_label_set_text(GTK_LABEL(app->lblRota), "Nenhuma ligacao rodoviaria disponivel entre os pontos selecionados.");
        gtk_label_set_text(GTK_LABEL(app->lblStatus), "Sem rota");
        atualizar_painel_progresso(app);
        gtk_widget_queue_draw(app->drawingArea);
        return;
    }

    snprintf(bufDist, sizeof(bufDist), "%.1f km", app->distanciaTotal);
    atualizar_tempo_estimado(app);

    int paradas = app->tamCaminho > 2 ? app->tamCaminho - 2 : 0;
    snprintf(bufParadas, sizeof(bufParadas), "%d", paradas);

    gtk_label_set_text(GTK_LABEL(app->lblDistancia), bufDist);
    gtk_label_set_text(GTK_LABEL(app->lblParadas), bufParadas);

    char rotaTexto[16384] = "";
    for (int i = 0; i < app->tamCaminho; i++) {
        int id = app->caminho[i];
        char etapa[220];
        if (i == 0) {
            snprintf(etapa, sizeof(etapa), "1. Origem: %s\n", app->mapa->cidades[id].nome);
        } else {
            float segKm = obter_distancia_segmento(app->mapa, app->caminho[i - 1], id);
            if (i == app->tamCaminho - 1) {
                snprintf(etapa, sizeof(etapa), "%d. Destino: %s (+%.0f km)",
                         i + 1, app->mapa->cidades[id].nome, segKm);
            } else {
                snprintf(etapa, sizeof(etapa), "%d. %s (+%.0f km)\n",
                         i + 1, app->mapa->cidades[id].nome, segKm);
            }
        }
        strncat(rotaTexto, etapa, sizeof(rotaTexto) - strlen(rotaTexto) - 1);
    }
    gtk_label_set_text(GTK_LABEL(app->lblRota), rotaTexto);
    gtk_label_set_text(GTK_LABEL(app->lblStatus), "Rota calculada");
    atualizar_painel_progresso(app);
    gtk_widget_queue_draw(app->drawingArea);
}

gboolean on_sim_tick(gpointer user_data) {
    AppData* app = (AppData*)user_data;
    if (!app->simulando || app->tamCaminho < 2 || app->distanciaTotal <= 0.0f) {
        app->simTimerId = 0;
        app->simulando = FALSE;
        return G_SOURCE_REMOVE;
    }

    double velKmh = obter_velocidade_kmh(app->modo);
    double dt = 0.03;
    double escalaBase = 300.0;
    double avancoKm = (velKmh / 3600.0) * escalaBase * app->multiplicadorSim * dt;

    app->distanciaPercorrida += avancoKm;
    if (app->distanciaPercorrida >= (double)app->distanciaTotal) {
        app->distanciaPercorrida = (double)app->distanciaTotal;
        atualizar_painel_progresso(app);
        gtk_label_set_text(GTK_LABEL(app->lblStatus), "Destino alcancado");
        gtk_widget_queue_draw(app->drawingArea);
        app->simTimerId = 0;
        app->simulando = FALSE;
        gtk_button_set_label(GTK_BUTTON(app->btnSimular), "Iniciar Simulacao");
        return G_SOURCE_REMOVE;
    }

    atualizar_painel_progresso(app);
    gtk_widget_queue_draw(app->drawingArea);
    return G_SOURCE_CONTINUE;
}

void on_simular_clicked(GtkButton* btn, gpointer user_data) {
    (void)btn;
    AppData* app = (AppData*)user_data;
    if (app->tamCaminho < 2 || app->distanciaTotal <= 0.0f) return;

    if (app->simulando) {
        parar_simulacao(app);
        gtk_label_set_text(GTK_LABEL(app->lblStatus), "Pausado");
    } else {
        if (app->distanciaPercorrida >= (double)app->distanciaTotal) {
            app->distanciaPercorrida = 0.0;
        }
        app->simulando = TRUE;
        gtk_button_set_label(GTK_BUTTON(app->btnSimular), "Pausar Simulacao");
        gtk_label_set_text(GTK_LABEL(app->lblStatus), "Em percurso");
        app->simTimerId = g_timeout_add(30, on_sim_tick, app);
    }
}

void on_reiniciar_sim_clicked(GtkButton* btn, gpointer user_data) {
    (void)btn;
    AppData* app = (AppData*)user_data;
    parar_simulacao(app);
    app->distanciaPercorrida = 0.0;
    atualizar_painel_progresso(app);
    gtk_label_set_text(GTK_LABEL(app->lblStatus), "Rota calculada");
    gtk_widget_queue_draw(app->drawingArea);
}

void on_modo_toggled(GtkToggleButton* btn, gpointer user_data) {
    if (!gtk_toggle_button_get_active(btn)) return;
    AppData* app = (AppData*)user_data;
    int modo = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "modo"));
    app->modo = (ModoTransporte)modo;
    atualizar_tempo_estimado(app);
    gtk_widget_queue_draw(app->drawingArea);
}

void on_vel_sim_toggled(GtkToggleButton* btn, gpointer user_data) {
    if (!gtk_toggle_button_get_active(btn)) return;
    AppData* app = (AppData*)user_data;
    int mult = GPOINTER_TO_INT(g_object_get_data(G_OBJECT(btn), "mult"));
    app->multiplicadorSim = (double)mult;
}

void draw_navigation_puck(cairo_t* cr, double x, double y, double angle, ModoTransporte modo) {
    cairo_save(cr);
    cairo_translate(cr, x, y);

    cairo_arc(cr, 0, 0, 14.0, 0, 2 * G_PI);
    cairo_set_source_rgba(cr, 0.06, 0.09, 0.16, 0.92);
    cairo_fill(cr);

    cairo_arc(cr, 0, 0, 14.0, 0, 2 * G_PI);
    if (modo == MODO_CARRO)
        cairo_set_source_rgb(cr, 0.23, 0.51, 0.96);
    else if (modo == MODO_BICICLETA)
        cairo_set_source_rgb(cr, 0.96, 0.62, 0.04);
    else
        cairo_set_source_rgb(cr, 0.06, 0.72, 0.50);
    cairo_set_line_width(cr, 2.4);
    cairo_stroke(cr);

    cairo_rotate(cr, angle);
    cairo_new_path(cr);
    cairo_move_to(cr, 8.5, 0.0);
    cairo_line_to(cr, -6.0, -5.5);
    cairo_line_to(cr, -3.0, 0.0);
    cairo_line_to(cr, -6.0, 5.5);
    cairo_close_path(cr);

    cairo_set_source_rgb(cr, 0.98, 0.99, 1.0);
    cairo_fill(cr);

    cairo_restore(cr);
}

void on_draw(GtkDrawingArea* area, cairo_t* cr, int width, int height, gpointer user_data) {
    AppData* app = (AppData*)user_data;
    (void)area;

    cairo_set_source_rgb(cr, 0.043, 0.059, 0.090);
    cairo_paint(cr);

    cairo_set_source_rgba(cr, 0.58, 0.64, 0.72, 0.055);
    cairo_set_line_width(cr, 1.0);
    double step = 56.0 * app->zoom;
    while (step > 140.0) step *= 0.5;
    if (step < 18.0) step = 18.0;
    double offX = fmod(app->panX, step);
    double offY = fmod(app->panY, step);
    for (double x = offX; x < width; x += step) {
        cairo_move_to(cr, x, 0);
        cairo_line_to(cr, x, height);
    }
    for (double y = offY; y < height; y += step) {
        cairo_move_to(cr, 0, y);
        cairo_line_to(cr, width, y);
    }
    cairo_stroke(cr);

    if (!app->mapa) return;

    int totalNos = app->mapa->numCidades < MAX_NOS ? app->mapa->numCidades : MAX_NOS;

    cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, 10.5);

    for (int u = 0; u < totalNos; u++) {
        double x1, y1;
        city_to_screen(app, app->coordX[u], app->coordY[u], width, height, &x1, &y1);

        Aresta* adj = app->mapa->cidades[u].listaAdj;
        while (adj != NULL) {
            int v = adj->destino;
            if (u < v && v < totalNos && !edge_in_path(app, u, v)) {
                double x2, y2;
                city_to_screen(app, app->coordX[v], app->coordY[v], width, height, &x2, &y2);

                if ((x1 < -50 && x2 < -50) || (x1 > width + 50 && x2 > width + 50) ||
                    (y1 < -50 && y2 < -50) || (y1 > height + 50 && y2 > height + 50)) {
                    adj = adj->prox;
                    continue;
                }

                cairo_set_source_rgba(cr, 0.45, 0.53, 0.65, 0.24);
                cairo_set_line_width(cr, 1.2);
                cairo_move_to(cr, x1, y1);
                cairo_line_to(cr, x2, y2);
                cairo_stroke(cr);

                if (app->zoom >= 2.2) {
                    double mx = (x1 + x2) * 0.5;
                    double my = (y1 + y2) * 0.5;
                    char kmStr[32];
                    snprintf(kmStr, sizeof(kmStr), "%.0f km", adj->distancia);
                    cairo_set_source_rgba(cr, 0.68, 0.75, 0.85, 0.80);
                    cairo_move_to(cr, mx + 3, my - 3);
                    cairo_show_text(cr, kmStr);
                }
            }
            adj = adj->prox;
        }
    }

    if (app->tamCaminho > 1) {
        cairo_set_line_cap(cr, CAIRO_LINE_CAP_ROUND);
        cairo_set_line_join(cr, CAIRO_LINE_JOIN_ROUND);

        cairo_set_source_rgb(cr, 0.11, 0.25, 0.52);
        cairo_set_line_width(cr, 8.0);
        for (int i = 0; i < app->tamCaminho; i++) {
            int id = app->caminho[i];
            double sx, sy;
            city_to_screen(app, app->coordX[id], app->coordY[id], width, height, &sx, &sy);
            if (i == 0) cairo_move_to(cr, sx, sy);
            else cairo_line_to(cr, sx, sy);
        }
        cairo_stroke(cr);

        cairo_set_source_rgb(cr, 0.23, 0.51, 0.96);
        cairo_set_line_width(cr, 4.6);
        for (int i = 0; i < app->tamCaminho; i++) {
            int id = app->caminho[i];
            double sx, sy;
            city_to_screen(app, app->coordX[id], app->coordY[id], width, height, &sx, &sy);
            if (i == 0) cairo_move_to(cr, sx, sy);
            else cairo_line_to(cr, sx, sy);
        }
        cairo_stroke(cr);

        double arrowX = 0.0, arrowY = 0.0, arrowAngle = 0.0;
        int segAtual = 0;
        double accKm = 0.0;

        for (int i = 0; i < app->tamCaminho - 1; i++) {
            int u = app->caminho[i];
            int v = app->caminho[i + 1];
            double segKm = (double)obter_distancia_segmento(app->mapa, u, v);
            double x1, y1, x2, y2;
            city_to_screen(app, app->coordX[u], app->coordY[u], width, height, &x1, &y1);
            city_to_screen(app, app->coordX[v], app->coordY[v], width, height, &x2, &y2);

            if (app->distanciaPercorrida <= accKm + segKm || i == app->tamCaminho - 2) {
                double t = (segKm > 0.0) ? (app->distanciaPercorrida - accKm) / segKm : 0.0;
                if (t < 0.0) t = 0.0;
                if (t > 1.0) t = 1.0;
                arrowX = x1 + t * (x2 - x1);
                arrowY = y1 + t * (y2 - y1);
                arrowAngle = atan2(y2 - y1, x2 - x1);
                segAtual = i;
                break;
            }
            accKm += segKm;
        }

        if (app->distanciaPercorrida > 0.0) {
            cairo_set_source_rgb(cr, 0.06, 0.72, 0.50);
            cairo_set_line_width(cr, 5.2);
            for (int i = 0; i <= segAtual; i++) {
                int id = app->caminho[i];
                double sx, sy;
                city_to_screen(app, app->coordX[id], app->coordY[id], width, height, &sx, &sy);
                if (i == 0) cairo_move_to(cr, sx, sy);
                else cairo_line_to(cr, sx, sy);
            }
            cairo_line_to(cr, arrowX, arrowY);
            cairo_stroke(cr);
        }

        cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
        cairo_set_font_size(cr, 11.0);
        for (int i = 0; i < app->tamCaminho - 1; i++) {
            int u = app->caminho[i];
            int v = app->caminho[i + 1];
            float distSeg = obter_distancia_segmento(app->mapa, u, v);
            double x1, y1, x2, y2;
            city_to_screen(app, app->coordX[u], app->coordY[u], width, height, &x1, &y1);
            city_to_screen(app, app->coordX[v], app->coordY[v], width, height, &x2, &y2);

            double distPx = hypot(x2 - x1, y2 - y1);
            if (distPx < 42.0 && app->zoom < 2.2) continue;

            double mx = (x1 + x2) * 0.5;
            double my = (y1 + y2) * 0.5;
            char segStr[32];
            snprintf(segStr, sizeof(segStr), "%.0f km", distSeg);

            cairo_text_extents_t ext;
            cairo_text_extents(cr, segStr, &ext);
            draw_rounded_rect(cr, mx - ext.width * 0.5 - 6, my - ext.height - 5, ext.width + 12, ext.height + 8, 4.0);
            cairo_set_source_rgba(cr, 0.07, 0.10, 0.16, 0.94);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, 0.23, 0.51, 0.96, 0.55);
            cairo_set_line_width(cr, 1.0);
            cairo_stroke(cr);

            cairo_set_source_rgb(cr, 0.88, 0.93, 0.99);
            cairo_move_to(cr, mx - ext.width * 0.5, my - 2);
            cairo_show_text(cr, segStr);
        }

        draw_navigation_puck(cr, arrowX, arrowY, arrowAngle, app->modo);

        if (app->distanciaPercorrida > 0.0) {
            char badgeKm[48];
            snprintf(badgeKm, sizeof(badgeKm), "%.1f km percorridos", app->distanciaPercorrida);
            cairo_select_font_face(cr, "Sans", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
            cairo_set_font_size(cr, 11.0);
            cairo_text_extents_t ext;
            cairo_text_extents(cr, badgeKm, &ext);
            double bx = arrowX - ext.width * 0.5;
            double by = arrowY - 20.0;
            draw_rounded_rect(cr, bx - 7, by - ext.height - 4, ext.width + 14, ext.height + 8, 5.0);
            cairo_set_source_rgba(cr, 0.06, 0.14, 0.12, 0.95);
            cairo_fill_preserve(cr);
            cairo_set_source_rgba(cr, 0.06, 0.72, 0.50, 0.65);
            cairo_set_line_width(cr, 1.0);
            cairo_stroke(cr);

            cairo_set_source_rgb(cr, 0.43, 0.91, 0.72);
            cairo_move_to(cr, bx, by);
            cairo_show_text(cr, badgeKm);
        }
    }

    for (int i = 0; i < totalNos; i++) {
        double sx, sy;
        city_to_screen(app, app->coordX[i], app->coordY[i], width, height, &sx, &sy);

        if (sx < -40 || sx > width + 40 || sy < -40 || sy > height + 40) continue;

        gboolean isOrig = (i == app->origemId);
        gboolean isDest = (i == app->destinoId);
        gboolean isHover = (i == app->hoverId);
        gboolean inPath = node_in_path(app, i);
        gboolean cap = is_capital(app->mapa->cidades[i].nome);

        double radius = cap ? 4.4 : 2.8;
        if (app->zoom >= 6.0) radius += 1.2;
        if (inPath) radius = 5.2;
        if (isOrig || isDest || isHover) radius = 7.4;

        cairo_arc(cr, sx, sy, radius, 0, 2 * G_PI);
        if (isOrig) cairo_set_source_rgb(cr, 0.06, 0.72, 0.50);
        else if (isDest) cairo_set_source_rgb(cr, 0.94, 0.27, 0.27);
        else if (inPath) cairo_set_source_rgb(cr, 0.35, 0.65, 1.00);
        else if (cap) cairo_set_source_rgb(cr, 0.88, 0.92, 0.98);
        else cairo_set_source_rgba(cr, 0.58, 0.66, 0.78, 0.75);
        cairo_fill(cr);

        if (cap || inPath || isOrig || isDest || isHover) {
            cairo_arc(cr, sx, sy, radius, 0, 2 * G_PI);
            if (isOrig || isDest) {
                cairo_set_source_rgb(cr, 0.98, 0.99, 1.0);
                cairo_set_line_width(cr, 2.0);
            } else if (inPath) {
                cairo_set_source_rgb(cr, 0.15, 0.39, 0.92);
                cairo_set_line_width(cr, 2.0);
            } else {
                cairo_set_source_rgb(cr, 0.05, 0.08, 0.12);
                cairo_set_line_width(cr, 1.3);
            }
            cairo_stroke(cr);
        }

        gboolean showLabel = isOrig || isDest || isHover || cap ||
                             (inPath && app->zoom >= 1.25) ||
                             (app->zoom >= 1.55);

        if (showLabel) {
            draw_rotulo_cidade(cr, app->mapa->cidades[i].nome, sx, sy, radius,
                               width, isOrig, isDest, isHover, inPath, cap, app->zoom);
        }
    }
}

void on_origem_changed(GObject* obj, GParamSpec* pspec, gpointer user_data) {
    (void)pspec;
    AppData* app = (AppData*)user_data;
    guint sel = gtk_drop_down_get_selected(GTK_DROP_DOWN(obj));
    if (sel != GTK_INVALID_LIST_POSITION && (int)sel < app->mapa->numCidades) {
        app->origemId = (int)sel;
        recalcular_rota(app);
    }
}

void on_destino_changed(GObject* obj, GParamSpec* pspec, gpointer user_data) {
    (void)pspec;
    AppData* app = (AppData*)user_data;
    guint sel = gtk_drop_down_get_selected(GTK_DROP_DOWN(obj));
    if (sel != GTK_INVALID_LIST_POSITION && (int)sel < app->mapa->numCidades) {
        app->destinoId = (int)sel;
        recalcular_rota(app);
    }
}

void on_inverter_clicked(GtkButton* btn, gpointer user_data) {
    (void)btn;
    AppData* app = (AppData*)user_data;
    if (!app->mapa || app->mapa->numCidades < 2) return;

    int temp = app->origemId;
    app->origemId = app->destinoId;
    app->destinoId = temp;

    g_signal_handlers_block_by_func(app->dropOrigem, on_origem_changed, app);
    g_signal_handlers_block_by_func(app->dropDestino, on_destino_changed, app);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(app->dropOrigem), (guint)app->origemId);
    gtk_drop_down_set_selected(GTK_DROP_DOWN(app->dropDestino), (guint)app->destinoId);
    g_signal_handlers_unblock_by_func(app->dropOrigem, on_origem_changed, app);
    g_signal_handlers_unblock_by_func(app->dropDestino, on_destino_changed, app);

    recalcular_rota(app);
}

void on_zoom_mais(GtkButton* btn, gpointer user_data) {
    (void)btn;
    AppData* app = (AppData*)user_data;
    double w = 0.0, h = 0.0;
    obter_dimensoes_mapa(app, &w, &h);
    aplicar_zoom_no_ponto(app, app->zoom * 1.25, w * 0.50, h * 0.50);
}

void on_zoom_menos(GtkButton* btn, gpointer user_data) {
    (void)btn;
    AppData* app = (AppData*)user_data;
    double w = 0.0, h = 0.0;
    obter_dimensoes_mapa(app, &w, &h);
    aplicar_zoom_no_ponto(app, app->zoom / 1.25, w * 0.50, h * 0.50);
}

void on_zoom_reset(GtkButton* btn, gpointer user_data) {
    (void)btn;
    AppData* app = (AppData*)user_data;
    app->zoom = 1.0;
    app->panX = 0.0;
    app->panY = 0.0;
    atualizar_label_zoom(app);
    if (app->drawingArea) {
        gtk_widget_queue_draw(app->drawingArea);
    }
}

gboolean on_scroll(GtkEventControllerScroll* controller, double dx, double dy, gpointer user_data) {
    (void)controller;
    (void)dx;
    AppData* app = (AppData*)user_data;
    double fator = (dy < 0) ? 1.18 : (1.0 / 1.18);
    aplicar_zoom_no_ponto(app, app->zoom * fator, app->mouseX, app->mouseY);
    return TRUE;
}

void on_motion(GtkEventControllerMotion* controller, double x, double y, gpointer user_data) {
    (void)controller;
    AppData* app = (AppData*)user_data;
    app->mouseX = x;
    app->mouseY = y;

    if (app->dragging) {
        app->panX = app->panStartX + (x - app->dragStartX);
        app->panY = app->panStartY + (y - app->dragStartY);
        gtk_widget_queue_draw(app->drawingArea);
        return;
    }

    double w = 0.0, h = 0.0;
    obter_dimensoes_mapa(app, &w, &h);
    int novoHover = -1;
    double melhorDist = 11.0;

    int totalNos = app->mapa->numCidades < MAX_NOS ? app->mapa->numCidades : MAX_NOS;
    for (int i = 0; i < totalNos; i++) {
        double sx, sy;
        city_to_screen(app, app->coordX[i], app->coordY[i], w, h, &sx, &sy);
        double d = hypot(x - sx, y - sy);
        if (d < melhorDist) {
            melhorDist = d;
            novoHover = i;
        }
    }

    if (novoHover != app->hoverId) {
        app->hoverId = novoHover;
        gtk_widget_queue_draw(app->drawingArea);
    }
}

void on_click_pressed(GtkGestureClick* gesture, int n_press, double x, double y, gpointer user_data) {
    (void)n_press;
    AppData* app = (AppData*)user_data;
    guint button = gtk_gesture_single_get_current_button(GTK_GESTURE_SINGLE(gesture));

    if (button == GDK_BUTTON_MIDDLE) {
        app->dragging = TRUE;
        app->dragStartX = x;
        app->dragStartY = y;
        app->panStartX = app->panX;
        app->panStartY = app->panY;
        return;
    }

    double w = 0.0, h = 0.0;
    obter_dimensoes_mapa(app, &w, &h);
    int clicado = -1;
    double melhorDist = 12.0;

    int totalNos = app->mapa->numCidades < MAX_NOS ? app->mapa->numCidades : MAX_NOS;
    for (int i = 0; i < totalNos; i++) {
        double sx, sy;
        city_to_screen(app, app->coordX[i], app->coordY[i], w, h, &sx, &sy);
        double d = hypot(x - sx, y - sy);
        if (d < melhorDist) {
            melhorDist = d;
            clicado = i;
        }
    }

    if (button == GDK_BUTTON_PRIMARY) {
        if (clicado != -1) {
            app->origemId = clicado;
            g_signal_handlers_block_by_func(app->dropOrigem, on_origem_changed, app);
            gtk_drop_down_set_selected(GTK_DROP_DOWN(app->dropOrigem), (guint)clicado);
            g_signal_handlers_unblock_by_func(app->dropOrigem, on_origem_changed, app);
            recalcular_rota(app);
        } else {
            app->dragging = TRUE;
            app->dragStartX = x;
            app->dragStartY = y;
            app->panStartX = app->panX;
            app->panStartY = app->panY;
        }
    } else if (button == GDK_BUTTON_SECONDARY) {
        if (clicado != -1) {
            app->destinoId = clicado;
            g_signal_handlers_block_by_func(app->dropDestino, on_destino_changed, app);
            gtk_drop_down_set_selected(GTK_DROP_DOWN(app->dropDestino), (guint)clicado);
            g_signal_handlers_unblock_by_func(app->dropDestino, on_destino_changed, app);
            recalcular_rota(app);
        }
    }
}

void on_click_released(GtkGestureClick* gesture, int n_press, double x, double y, gpointer user_data) {
    (void)gesture;
    (void)n_press;
    (void)x;
    (void)y;
    AppData* app = (AppData*)user_data;
    app->dragging = FALSE;
}

void on_window_close(GtkWindow* win, gpointer user_data) {
    (void)win;
    AppData* app = (AppData*)user_data;
    parar_simulacao(app);
    if (app->mapa) {
        liberarGrafo(app->mapa);
        app->mapa = NULL;
    }
}

void activate(GtkApplication* app_gtk, gpointer user_data) {
    AppData* app = (AppData*)user_data;

    app->mapa = criarGrafo(32);
    if (!carregarDados(app->mapa, ARQUIVO_DADOS)) {
        for (int i = 0; i < (int)(sizeof(CAPITAIS) / sizeof(CAPITAIS[0])); i++) {
            cadastrarCidade(app->mapa, (char*)CAPITAIS[i]);
        }
    }

    for (int i = 0; i < app->mapa->numCidades; i++) {
        trim_nome_cidade(app->mapa->cidades[i].nome);
    }
    conectar_malha_capitais_gui(app->mapa);
    inicializar_coordenadas_mapa(app);

    int n = app->mapa->numCidades;
    app->origemId = n > 0 ? 0 : -1;
    app->destinoId = n > 1 ? 1 : -1;
    app->hoverId = -1;
    app->tamCaminho = 0;
    app->distanciaTotal = -1.0f;
    app->modo = MODO_CARRO;
    app->distanciaPercorrida = 0.0;
    app->multiplicadorSim = 3.0;
    app->simulando = FALSE;
    app->simTimerId = 0;
    app->fontSizeRota = 15;
    app->zoom = 1.0;
    app->panX = 0.0;
    app->panY = 0.0;
    app->dragging = FALSE;

    GtkCssProvider* css = gtk_css_provider_new();
    gtk_css_provider_load_from_string(css,
        "window, .background { background-color: #0b0f17; color: #f3f4f6; }"
        ".panel { background-color: #111827; border-right: 1px solid #1f2937; }"
        ".card { background-color: #172033; border: 1px solid #24324d; border-radius: 10px; padding: 8px; }"
        ".title { font-size: 18px; font-weight: 700; color: #f9fafb; }"
        ".subtitle { font-size: 11px; color: #9ca3af; }"
        ".section-lbl { font-size: 12px; font-weight: 700; color: #cbd5e1; }"
        ".metric-val { font-size: 14px; font-weight: 700; color: #f8fafc; }"
        ".metric-lbl { font-size: 11px; color: #9ca3af; }"
        ".badge-ok { background-image: none; background-color: #064e3b; color: #6ee7b7; border-radius: 6px; padding: 4px 8px; font-size: 11px; font-weight: 700; }"
        ".floating-box { background-image: none; background-color: #111827; border: 1px solid #24324d; border-radius: 10px; padding: 6px 10px; }"
        "button, button.secondary { background-image: none; background-color: #1e293b; color: #f8fafc; border: 1px solid #334155; border-radius: 8px; padding: 5px 8px; }"
        "button label, button.secondary label { color: #f8fafc; }"
        "button:hover, button.secondary:hover { background-image: none; background-color: #273549; color: #ffffff; }"
        "button:checked, button.secondary:checked { background-image: none; background-color: #2563eb; color: #ffffff; border-color: #3b82f6; }"
        "button:checked label, button.secondary:checked label { color: #ffffff; }"
        "button.primary { background-image: none; background-color: #2563eb; color: #ffffff; border: 1px solid #3b82f6; font-weight: 700; border-radius: 8px; padding: 7px 10px; }"
        "button.primary label { color: #ffffff; }"
        "button.primary:hover { background-image: none; background-color: #1d4ed8; color: #ffffff; }"
        "dropdown > button, dropdown > button > box, combobox > box { background-image: none; background-color: #172033; color: #f8fafc; border: 1px solid #334155; border-radius: 8px; }"
        "dropdown > button label { color: #f8fafc; }"
        "progressbar progress { background-image: none; background-color: #10b981; border-radius: 6px; min-height: 8px; }"
        "progressbar trough { background-image: none; background-color: #1e293b; border-radius: 6px; min-height: 8px; }"
    );
    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(), GTK_STYLE_PROVIDER(css), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );

    app->fontCssProvider = gtk_css_provider_new();
    atualizar_fonte_lateral(app);
    gtk_style_context_add_provider_for_display(
        gdk_display_get_default(), GTK_STYLE_PROVIDER(app->fontCssProvider), GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );

    app->win = gtk_application_window_new(app_gtk);
    gtk_window_set_title(GTK_WINDOW(app->win), "Sistema de Navegacao GPS — Malha Rodoviaria Nacional");
    gtk_window_set_default_size(GTK_WINDOW(app->win), 1360, 820);
    g_signal_connect(app->win, "close-request", G_CALLBACK(on_window_close), app);

    GtkWidget* mainLayout = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_window_set_child(GTK_WINDOW(app->win), mainLayout);

    GtkWidget* scroller = gtk_scrolled_window_new();
    gtk_widget_set_size_request(scroller, SIDEBAR_WIDTH, -1);
    gtk_widget_set_hexpand(scroller, FALSE);
    gtk_widget_set_halign(scroller, GTK_ALIGN_START);
    gtk_widget_set_vexpand(scroller, TRUE);
    gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroller), GTK_POLICY_NEVER, GTK_POLICY_AUTOMATIC);
    gtk_box_append(GTK_BOX(mainLayout), scroller);

    GtkWidget* sidebar = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_widget_set_size_request(sidebar, SIDEBAR_WIDTH - 4, -1);
    gtk_widget_set_margin_start(sidebar, 12);
    gtk_widget_set_margin_end(sidebar, 12);
    gtk_widget_set_margin_top(sidebar, 12);
    gtk_widget_set_margin_bottom(sidebar, 12);
    gtk_widget_add_css_class(sidebar, "panel");
    gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scroller), sidebar);

    GtkWidget* headerBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(sidebar), headerBox);

    GtkWidget* titleBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_hexpand(titleBox, TRUE);
    gtk_box_append(GTK_BOX(headerBox), titleBox);

    GtkWidget* lblTitle = gtk_label_new("Navegacao GPS");
    gtk_widget_set_halign(lblTitle, GTK_ALIGN_START);
    gtk_widget_add_css_class(lblTitle, "title");
    gtk_box_append(GTK_BOX(titleBox), lblTitle);

    GtkWidget* lblSub = gtk_label_new("Malha Rodoviaria • Dijkstra");
    gtk_widget_set_halign(lblSub, GTK_ALIGN_START);
    gtk_widget_add_css_class(lblSub, "subtitle");
    gtk_box_append(GTK_BOX(titleBox), lblSub);

    app->lblStatus = gtk_label_new("Rota calculada");
    gtk_widget_add_css_class(app->lblStatus, "badge-ok");
    gtk_box_append(GTK_BOX(headerBox), app->lblStatus);

    GtkWidget* lblModo = gtk_label_new("Modo de Transporte");
    gtk_widget_set_halign(lblModo, GTK_ALIGN_START);
    gtk_widget_add_css_class(lblModo, "section-lbl");
    gtk_box_append(GTK_BOX(sidebar), lblModo);

    GtkWidget* modoBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_append(GTK_BOX(sidebar), modoBox);

    GtkWidget* btnCarro = gtk_toggle_button_new_with_label("Carro");
    GtkWidget* btnBike = gtk_toggle_button_new_with_label("Bike");
    GtkWidget* btnPe = gtk_toggle_button_new_with_label("A pe");
    gtk_toggle_button_set_group(GTK_TOGGLE_BUTTON(btnBike), GTK_TOGGLE_BUTTON(btnCarro));
    gtk_toggle_button_set_group(GTK_TOGGLE_BUTTON(btnPe), GTK_TOGGLE_BUTTON(btnCarro));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(btnCarro), TRUE);

    gtk_widget_set_hexpand(btnCarro, TRUE);
    gtk_widget_set_hexpand(btnBike, TRUE);
    gtk_widget_set_hexpand(btnPe, TRUE);
    gtk_widget_add_css_class(btnCarro, "secondary");
    gtk_widget_add_css_class(btnBike, "secondary");
    gtk_widget_add_css_class(btnPe, "secondary");

    g_object_set_data(G_OBJECT(btnCarro), "modo", GINT_TO_POINTER(MODO_CARRO));
    g_object_set_data(G_OBJECT(btnBike), "modo", GINT_TO_POINTER(MODO_BICICLETA));
    g_object_set_data(G_OBJECT(btnPe), "modo", GINT_TO_POINTER(MODO_A_PE));
    g_signal_connect(btnCarro, "toggled", G_CALLBACK(on_modo_toggled), app);
    g_signal_connect(btnBike, "toggled", G_CALLBACK(on_modo_toggled), app);
    g_signal_connect(btnPe, "toggled", G_CALLBACK(on_modo_toggled), app);

    gtk_box_append(GTK_BOX(modoBox), btnCarro);
    gtk_box_append(GTK_BOX(modoBox), btnBike);
    gtk_box_append(GTK_BOX(modoBox), btnPe);

    GtkStringList* listaOrig = gtk_string_list_new(NULL);
    GtkStringList* listaDest = gtk_string_list_new(NULL);
    for (int i = 0; i < n; i++) {
        gtk_string_list_append(listaOrig, app->mapa->cidades[i].nome);
        gtk_string_list_append(listaDest, app->mapa->cidades[i].nome);
    }

    GtkWidget* lblOrig = gtk_label_new("Cidade de Origem");
    gtk_widget_set_halign(lblOrig, GTK_ALIGN_START);
    gtk_widget_add_css_class(lblOrig, "section-lbl");
    gtk_box_append(GTK_BOX(sidebar), lblOrig);

    app->dropOrigem = gtk_drop_down_new(G_LIST_MODEL(listaOrig), NULL);
    configurar_dropdown_busca(app->dropOrigem);
    if (app->origemId >= 0) gtk_drop_down_set_selected(GTK_DROP_DOWN(app->dropOrigem), (guint)app->origemId);
    g_signal_connect(app->dropOrigem, "notify::selected", G_CALLBACK(on_origem_changed), app);
    gtk_box_append(GTK_BOX(sidebar), app->dropOrigem);

    GtkWidget* btnInverter = gtk_button_new_with_label("Inverter Origem e Destino");
    gtk_widget_add_css_class(btnInverter, "secondary");
    g_signal_connect(btnInverter, "clicked", G_CALLBACK(on_inverter_clicked), app);
    gtk_box_append(GTK_BOX(sidebar), btnInverter);

    GtkWidget* lblDest = gtk_label_new("Cidade de Destino");
    gtk_widget_set_halign(lblDest, GTK_ALIGN_START);
    gtk_widget_add_css_class(lblDest, "section-lbl");
    gtk_box_append(GTK_BOX(sidebar), lblDest);

    app->dropDestino = gtk_drop_down_new(G_LIST_MODEL(listaDest), NULL);
    configurar_dropdown_busca(app->dropDestino);
    if (app->destinoId >= 0) gtk_drop_down_set_selected(GTK_DROP_DOWN(app->dropDestino), (guint)app->destinoId);
    g_signal_connect(app->dropDestino, "notify::selected", G_CALLBACK(on_destino_changed), app);
    gtk_box_append(GTK_BOX(sidebar), app->dropDestino);

    GtkWidget* gridBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(sidebar), gridBox);

    GtkWidget* cardDist = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_hexpand(cardDist, TRUE);
    gtk_widget_add_css_class(cardDist, "card");
    GtkWidget* lblDistTit = gtk_label_new("Distancia");
    gtk_widget_add_css_class(lblDistTit, "metric-lbl");
    app->lblDistancia = gtk_label_new("-- km");
    gtk_widget_add_css_class(app->lblDistancia, "metric-val");
    gtk_box_append(GTK_BOX(cardDist), lblDistTit);
    gtk_box_append(GTK_BOX(cardDist), app->lblDistancia);
    gtk_box_append(GTK_BOX(gridBox), cardDist);

    GtkWidget* cardTempo = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_hexpand(cardTempo, TRUE);
    gtk_widget_add_css_class(cardTempo, "card");
    GtkWidget* lblTempoTit = gtk_label_new("Tempo Est.");
    gtk_widget_add_css_class(lblTempoTit, "metric-lbl");
    app->lblTempo = gtk_label_new("--");
    gtk_widget_add_css_class(app->lblTempo, "metric-val");
    gtk_box_append(GTK_BOX(cardTempo), lblTempoTit);
    gtk_box_append(GTK_BOX(cardTempo), app->lblTempo);
    gtk_box_append(GTK_BOX(gridBox), cardTempo);

    GtkWidget* cardParadas = gtk_box_new(GTK_ORIENTATION_VERTICAL, 2);
    gtk_widget_set_hexpand(cardParadas, TRUE);
    gtk_widget_add_css_class(cardParadas, "card");
    GtkWidget* lblParadasTit = gtk_label_new("Conexoes");
    gtk_widget_add_css_class(lblParadasTit, "metric-lbl");
    app->lblParadas = gtk_label_new("0");
    gtk_widget_add_css_class(app->lblParadas, "metric-val");
    gtk_box_append(GTK_BOX(cardParadas), lblParadasTit);
    gtk_box_append(GTK_BOX(cardParadas), app->lblParadas);
    gtk_box_append(GTK_BOX(gridBox), cardParadas);

    GtkWidget* simCard = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_add_css_class(simCard, "card");
    gtk_box_append(GTK_BOX(sidebar), simCard);

    GtkWidget* progTop = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_append(GTK_BOX(simCard), progTop);

    GtkWidget* boxAndado = gtk_box_new(GTK_ORIENTATION_VERTICAL, 1);
    gtk_widget_set_hexpand(boxAndado, TRUE);
    GtkWidget* lblAndTit = gtk_label_new("Percorrido");
    gtk_widget_add_css_class(lblAndTit, "metric-lbl");
    app->lblAndado = gtk_label_new("0,0 km");
    gtk_widget_add_css_class(app->lblAndado, "metric-val");
    gtk_box_append(GTK_BOX(boxAndado), lblAndTit);
    gtk_box_append(GTK_BOX(boxAndado), app->lblAndado);
    gtk_box_append(GTK_BOX(progTop), boxAndado);

    GtkWidget* boxRest = gtk_box_new(GTK_ORIENTATION_VERTICAL, 1);
    gtk_widget_set_halign(boxRest, GTK_ALIGN_END);
    GtkWidget* lblRestTit = gtk_label_new("Restante");
    gtk_widget_add_css_class(lblRestTit, "metric-lbl");
    app->lblRestante = gtk_label_new("-- km");
    gtk_widget_add_css_class(app->lblRestante, "metric-val");
    gtk_box_append(GTK_BOX(boxRest), lblRestTit);
    gtk_box_append(GTK_BOX(boxRest), app->lblRestante);
    gtk_box_append(GTK_BOX(progTop), boxRest);

    app->progressBar = gtk_progress_bar_new();
    gtk_box_append(GTK_BOX(simCard), app->progressBar);

    GtkWidget* simBtns = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_box_append(GTK_BOX(simCard), simBtns);

    app->btnSimular = gtk_button_new_with_label("Iniciar Simulacao");
    gtk_widget_set_hexpand(app->btnSimular, TRUE);
    gtk_widget_add_css_class(app->btnSimular, "primary");
    g_signal_connect(app->btnSimular, "clicked", G_CALLBACK(on_simular_clicked), app);
    gtk_box_append(GTK_BOX(simBtns), app->btnSimular);

    GtkWidget* btnZerar = gtk_button_new_with_label("Zerar");
    gtk_widget_add_css_class(btnZerar, "secondary");
    g_signal_connect(btnZerar, "clicked", G_CALLBACK(on_reiniciar_sim_clicked), app);
    gtk_box_append(GTK_BOX(simBtns), btnZerar);

    GtkWidget* velBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_append(GTK_BOX(simCard), velBox);

    GtkWidget* btn1x = gtk_toggle_button_new_with_label("1x");
    GtkWidget* btn3x = gtk_toggle_button_new_with_label("3x");
    GtkWidget* btn10x = gtk_toggle_button_new_with_label("10x");
    gtk_toggle_button_set_group(GTK_TOGGLE_BUTTON(btn3x), GTK_TOGGLE_BUTTON(btn1x));
    gtk_toggle_button_set_group(GTK_TOGGLE_BUTTON(btn10x), GTK_TOGGLE_BUTTON(btn1x));
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(btn3x), TRUE);

    gtk_widget_set_hexpand(btn1x, TRUE);
    gtk_widget_set_hexpand(btn3x, TRUE);
    gtk_widget_set_hexpand(btn10x, TRUE);
    gtk_widget_add_css_class(btn1x, "secondary");
    gtk_widget_add_css_class(btn3x, "secondary");
    gtk_widget_add_css_class(btn10x, "secondary");

    g_object_set_data(G_OBJECT(btn1x), "mult", GINT_TO_POINTER(1));
    g_object_set_data(G_OBJECT(btn3x), "mult", GINT_TO_POINTER(3));
    g_object_set_data(G_OBJECT(btn10x), "mult", GINT_TO_POINTER(10));
    g_signal_connect(btn1x, "toggled", G_CALLBACK(on_vel_sim_toggled), app);
    g_signal_connect(btn3x, "toggled", G_CALLBACK(on_vel_sim_toggled), app);
    g_signal_connect(btn10x, "toggled", G_CALLBACK(on_vel_sim_toggled), app);

    gtk_box_append(GTK_BOX(velBox), btn1x);
    gtk_box_append(GTK_BOX(velBox), btn3x);
    gtk_box_append(GTK_BOX(velBox), btn10x);

    GtkWidget* rotaHeader = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
    gtk_box_append(GTK_BOX(sidebar), rotaHeader);

    GtkWidget* lblRotaTit = gtk_label_new("Trajeto");
    gtk_widget_set_halign(lblRotaTit, GTK_ALIGN_START);
    gtk_widget_set_hexpand(lblRotaTit, TRUE);
    gtk_widget_add_css_class(lblRotaTit, "section-lbl");
    gtk_box_append(GTK_BOX(rotaHeader), lblRotaTit);

    app->lblFontZoom = gtk_label_new("15px");
    gtk_widget_add_css_class(app->lblFontZoom, "metric-lbl");
    gtk_box_append(GTK_BOX(rotaHeader), app->lblFontZoom);

    GtkWidget* btnFontMenos = gtk_button_new_with_label("A-");
    GtkWidget* btnFontMais = gtk_button_new_with_label("A+");
    gtk_widget_add_css_class(btnFontMenos, "secondary");
    gtk_widget_add_css_class(btnFontMais, "secondary");
    g_signal_connect(btnFontMenos, "clicked", G_CALLBACK(on_font_diminuir), app);
    g_signal_connect(btnFontMais, "clicked", G_CALLBACK(on_font_aumentar), app);
    gtk_box_append(GTK_BOX(rotaHeader), btnFontMenos);
    gtk_box_append(GTK_BOX(rotaHeader), btnFontMais);

    app->lblRota = gtk_label_new("");
    gtk_widget_set_halign(app->lblRota, GTK_ALIGN_START);
    gtk_label_set_wrap(GTK_LABEL(app->lblRota), TRUE);
    gtk_widget_add_css_class(app->lblRota, "route-text");
    gtk_box_append(GTK_BOX(sidebar), app->lblRota);

    GtkWidget* mapOverlay = gtk_overlay_new();
    gtk_widget_set_hexpand(mapOverlay, TRUE);
    gtk_widget_set_vexpand(mapOverlay, TRUE);
    gtk_box_append(GTK_BOX(mainLayout), mapOverlay);

    app->drawingArea = gtk_drawing_area_new();
    gtk_widget_set_hexpand(app->drawingArea, TRUE);
    gtk_widget_set_vexpand(app->drawingArea, TRUE);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(app->drawingArea), on_draw, app, NULL);
    gtk_overlay_set_child(GTK_OVERLAY(mapOverlay), app->drawingArea);

    GtkEventController* scrollCtrl = gtk_event_controller_scroll_new(GTK_EVENT_CONTROLLER_SCROLL_VERTICAL);
    g_signal_connect(scrollCtrl, "scroll", G_CALLBACK(on_scroll), app);
    gtk_widget_add_controller(app->drawingArea, scrollCtrl);

    GtkEventController* motionCtrl = gtk_event_controller_motion_new();
    g_signal_connect(motionCtrl, "motion", G_CALLBACK(on_motion), app);
    gtk_widget_add_controller(app->drawingArea, motionCtrl);

    GtkGesture* clickGesture = gtk_gesture_click_new();
    gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(clickGesture), 0);
    g_signal_connect(clickGesture, "pressed", G_CALLBACK(on_click_pressed), app);
    g_signal_connect(clickGesture, "released", G_CALLBACK(on_click_released), app);
    gtk_widget_add_controller(app->drawingArea, GTK_EVENT_CONTROLLER(clickGesture));

    GtkWidget* helpBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_halign(helpBox, GTK_ALIGN_END);
    gtk_widget_set_valign(helpBox, GTK_ALIGN_START);
    gtk_widget_set_margin_top(helpBox, 14);
    gtk_widget_set_margin_end(helpBox, 14);
    gtk_widget_add_css_class(helpBox, "floating-box");
    GtkWidget* lblHelp = gtk_label_new("Clique esq.: Origem  |  Clique dir.: Destino  |  Arrastar/Scroll: Mover e Zoom");
    gtk_widget_add_css_class(lblHelp, "metric-lbl");
    gtk_box_append(GTK_BOX(helpBox), lblHelp);
    gtk_overlay_add_overlay(GTK_OVERLAY(mapOverlay), helpBox);

    GtkWidget* zoomBox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_widget_set_halign(zoomBox, GTK_ALIGN_END);
    gtk_widget_set_valign(zoomBox, GTK_ALIGN_END);
    gtk_widget_set_margin_bottom(zoomBox, 18);
    gtk_widget_set_margin_end(zoomBox, 18);
    gtk_widget_add_css_class(zoomBox, "floating-box");
    gtk_overlay_add_overlay(GTK_OVERLAY(mapOverlay), zoomBox);

    app->lblZoom = gtk_label_new("Zoom: 100%");
    gtk_widget_add_css_class(app->lblZoom, "metric-lbl");
    gtk_box_append(GTK_BOX(zoomBox), app->lblZoom);

    GtkWidget* btnZoomMenos = gtk_button_new_with_label("-");
    GtkWidget* btnZoomMais = gtk_button_new_with_label("+");
    GtkWidget* btnCentralizar = gtk_button_new_with_label("Centralizar");
    gtk_widget_add_css_class(btnZoomMenos, "secondary");
    gtk_widget_add_css_class(btnZoomMais, "secondary");
    gtk_widget_add_css_class(btnCentralizar, "secondary");
    g_signal_connect(btnZoomMenos, "clicked", G_CALLBACK(on_zoom_menos), app);
    g_signal_connect(btnZoomMais, "clicked", G_CALLBACK(on_zoom_mais), app);
    g_signal_connect(btnCentralizar, "clicked", G_CALLBACK(on_zoom_reset), app);
    gtk_box_append(GTK_BOX(zoomBox), btnZoomMenos);
    gtk_box_append(GTK_BOX(zoomBox), btnZoomMais);
    gtk_box_append(GTK_BOX(zoomBox), btnCentralizar);

    recalcular_rota(app);
    gtk_window_present(GTK_WINDOW(app->win));
}

int main(int argc, char** argv) {
    AppData app;
    memset(&app, 0, sizeof(AppData));

    GtkApplication* app_gtk = gtk_application_new("br.edu.seminario.gps", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app_gtk, "activate", G_CALLBACK(activate), &app);
    int status = g_application_run(G_APPLICATION(app_gtk), argc, argv);
    g_object_unref(app_gtk);
    return status;
}
