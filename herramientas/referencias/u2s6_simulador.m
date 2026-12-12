function R = u2s6_simulador()
% U2S6_SIMULADOR  Evaluacion de rendimiento del controlador difuso del pasillo.
%
%   Automatas y Expertos - Unidad 2 - Sesion 6
%   Ingenieria Mecatronica - Universidad Ecotec
%
%   Simula en lazo cerrado el controlador difuso disenado en la Sesion 5,
%   calcula las cuatro metricas de rendimiento y compara dos versiones.
%   Funciona en MATLAB y en Octave. NO requiere ningun toolbox.
%
%   Uso:   u2s6_simulador          (imprime la tabla y dibuja las graficas)
%          R = u2s6_simulador;     (ademas devuelve todos los resultados)
%
%   Para probar otro cambio: edite el bloque 2 (LA VARIANTE V2).
%
%   Comprobacion: con el archivo tal como se entrega, V1 debe dar una
%   sobreoscilacion de 22,4 % y V2 de 13,6 %; el caso C2 del banco debe
%   dar -21,4 grados en V1, igual que el ejemplo resuelto de la Sesion 5.

% =====================================================================
% 1. EL CONTROLADOR DE LA S5   (no se toca: es el diseno original)
% =====================================================================
% Conjuntos de entrada, en metros. Trapecio [a b c d]:
%   sube de 0 en a hasta 1 en b, se mantiene hasta c, baja a 0 en d.
V1.cerca = [0.0  0.0  0.5  1.5];   % plena hasta 0,5 m; cae a 0 en 1,5 m
V1.media = [0.8  1.3  1.3  1.8];   % triangular 0,8 - 1,3 - 1,8 m
V1.lejos = [1.2  2.0  99   99 ];   % sube de 0 en 1,2 m a plena en 2,0 m

% Singletons de salida, en grados.  Negativo = izquierda.
%           [Izquierda  Recto  Derecha]
V1.ang   = [   -30        0      30   ];
% Si su diseno usa mas etiquetas, amplie esta lista y use sus indices en la
% tabla de reglas. Por ejemplo, con cinco:
%   V1.ang = [-40 -20 0 20 40];   % 1=IzqFuerte 2=IzqModerado 3=Recto 4=DerMod 5=DerFuerte

% Base de reglas.  Fila = sensor izquierdo, columna = sensor derecho.
% Valor:  1 = Izquierda,  2 = Recto,  3 = Derecha.
%                 Der:Cerca  Der:Media  Der:Lejos
V1.reglas = [        2          3          3    ;   % Izq: Cerca
                     1          2          3    ;   % Izq: Media
                     1          1          2    ];  % Izq: Lejos

V1.nombre = 'V1 (original)';

% =====================================================================
% 2. LA VARIANTE V2   <-- AQUI SE PROPONE UN SOLO CAMBIO
% =====================================================================
V2 = V1;                              % V2 parte de V1...
V2.nombre = 'V2 (ajustada)';

V2.ang = [-18 0 18];                  % CAMBIO: atenuar consecuentes de +-30 a +-18

% --- Otros cambios para probar (descomente UNO y comente el de arriba) ---
% V2.ang    = [-24 0 24];                 % atenuar menos: +-24 grados
% V2.media  = [0.6 1.3 1.3 2.0];          % ensanchar el traslape de "Media"
% V2.reglas(1,2) = 2;                     % regla (Cerca,Media): Derecha -> Recto

% =====================================================================
% 2b. CASOS PROPIOS DEL BANCO DE PRUEBAS
% =====================================================================
% C1 a C5 vienen fijos (diapositiva 12). Aqui cada equipo agrega los suyos:
% uno tipico y uno extremo, con las distancias que quiera probar.
%            nombre                 izquierda(m)  derecha(m)
mios = { 'Propio 1 (tipico)',           1.2,        0.8  ; ...
         'Propio 2 (extremo)',          0.3,        1.9  };

% Para no agregar ninguno, deje:  mios = {};

% =====================================================================
% 3. CONDICIONES DEL ENSAYO   (el robot y el pasillo)
% =====================================================================
E.W    = 2.0;    % ancho del pasillo, m
E.y0   = 0.4;    % posicion inicial respecto de la pared izquierda, m
E.r    = 1.0;    % referencia: centrado, m
E.v    = 0.7;    % velocidad de avance, m/s
E.tau  = 1.5;    % retardo de rumbo (primer orden), s
E.Ts   = 0.1;    % periodo de control, s
E.T    = 20;     % duracion del ensayo, s
E.dt   = 0.02;   % paso de integracion, s

% =====================================================================
% 4. LIMITES DE ACEPTACION   (los fija el docente)
% =====================================================================
L.OS    = 15;    % sobreoscilacion maxima, %
L.err   = 0.05;  % error en estado estable maximo, m
L.t90   = 4.5;   % tiempo hasta el 90 % maximo, s
L.dumax = 5;     % salto maximo de la orden de giro, grados por paso

% =====================================================================
% 5. SIMULACION Y METRICAS
% =====================================================================
[t1, y1, u1] = simular(V1, E);   m1 = metricas(t1, y1, u1, E);
[t2, y2, u2] = simular(V2, E);   m2 = metricas(t2, y2, u2, E);

imprimir_tabla(V1, V2, m1, m2, L, E);
banco_estatico(V1, V2, mios);
graficar(t1, y1, u1, t2, y2, u2, E, L);

R.E = E;  R.L = L;
R.V1 = V1;  R.m1 = m1;  R.t = t1;  R.y1 = y1;  R.u1 = u1;
R.V2 = V2;  R.m2 = m2;              R.y2 = y2;  R.u2 = u2;

% Descomente para exportar el registro a CSV (t, y_V1, u_V1, y_V2, u_V2):
% exportar_csv('registro_u2s6.csv', t1, y1, u1, y2, u2);

end % ===================== fin del programa principal ==================


% =====================================================================
%                        FUNCIONES AUXILIARES
% =====================================================================

function m = pertenencia(x, p)
% Grado de pertenencia de x al trapecio p = [a b c d].
a = p(1); b = p(2); c = p(3); d = p(4);
if b > a,  sube = (x - a) / (b - a);  else  sube = 1;  end
if d > c,  baja = (d - x) / (d - c);  else  baja = 1;  end
m = min([sube, 1, baja]);
if m < 0,  m = 0;  end
end


function u = inferir(dI, dD, C)
% Un paso del controlador difuso: dos distancias (m) -> giro ordenado (grados).
% Y = minimo, agregacion por maximo, promedio ponderado de singletons.
mI = [pertenencia(dI, C.cerca), pertenencia(dI, C.media), pertenencia(dI, C.lejos)];
mD = [pertenencia(dD, C.cerca), pertenencia(dD, C.media), pertenencia(dD, C.lejos)];

act = zeros(1, length(C.ang));         % una activacion por etiqueta de salida
for i = 1:3
    for j = 1:3
        k = C.reglas(i, j);
        w = min(mI(i), mD(j));         % operador Y
        if w > act(k),  act(k) = w;  end   % agregacion por maximo
    end
end

s = sum(act);
if s == 0
    u = 0;                             % ninguna regla activa: no girar
else
    u = sum(act .* C.ang) / s;         % promedio ponderado
end
end


function [t, y, u] = simular(C, E)
% Lazo cerrado: el control se recalcula cada E.Ts, la planta se integra cada E.dt.
%   rumbo:    d(theta)/dt = (theta_ordenado - theta) / tau
%   posicion: dy/dt       = v * sin(theta)
n    = round(E.T / E.dt);
cada = round(E.Ts / E.dt);
t = (0:n)' * E.dt;
y = zeros(n+1, 1);
u = zeros(n+1, 1);

yy = E.y0;  th = 0;  uu = 0;
for i = 0:n
    if mod(i, cada) == 0
        uu = inferir(yy, E.W - yy, C);     % lee ambos sensores
    end
    y(i+1) = yy;
    u(i+1) = uu;
    th = th + E.dt / E.tau * (uu * pi / 180 - th);
    yy = yy + E.dt * E.v * sin(th);
end
end


function m = metricas(t, y, u, E)
% Las cuatro metricas de la Sesion 6, mas el tiempo de establecimiento.
dt = E.dt;
yf = y(end);                 % valor final = ultima muestra
dy = yf - E.y0;              % tamano de la transicion
m.yf   = yf;
m.pico = max(y);

m.OS = (m.pico - yf) / dy * 100;        % sobreoscilacion, %
if m.OS < 0,  m.OS = 0;  end

m.err = abs(E.r - yf);                  % error en estado estable, m

y90 = E.y0 + 0.9 * dy;                  % 90 % de la transicion
k = find(y >= y90, 1, 'first');
m.t90 = t(k-1) + (y90 - y(k-1)) / (y(k) - y(k-1)) * dt;

banda = 0.05 * abs(dy);                 % banda +-5 % ALREDEDOR DEL VALOR FINAL
fuera = find(abs(y - yf) > banda);
if isempty(fuera)
    m.ts = 0;
elseif fuera(end) + 1 > length(t)
    m.ts = NaN;                         % no se establecio dentro del ensayo
else
    m.ts = t(fuera(end) + 1);
end

uc = u(1:round(E.Ts/dt):end);           % la orden, muestreada cada Ts
m.dumax = max(abs(diff(uc)));           % suavidad, grados por paso
m.umax  = max(abs(uc));
end


function imprimir_tabla(V1, V2, m1, m2, L, E)
fprintf('\n');
fprintf('================================================================\n');
fprintf(' U2S6 - Rendimiento del controlador difuso del pasillo\n');
fprintf('================================================================\n');
fprintf(' Ensayo: y0 = %.2f m  ref = %.2f m  v = %.1f m/s  tau = %.1f s  Ts = %.2f s\n', ...
        E.y0, E.r, E.v, E.tau, E.Ts);
fprintf(' Limites: OS <= %g %%   error <= %.2f m   t90 <= %.1f s   max|du| <= %g deg\n\n', ...
        L.OS, L.err, L.t90, L.dumax);
fprintf(' %-26s %12s %12s   %s\n', 'Metrica', 'V1', 'V2', 'Limite');
fprintf(' %s\n', repmat('-', 1, 62));
fila('Sobreoscilacion (%)',      m1.OS,    m2.OS,    L.OS,    '%10.1f');
fila('Error estable (m)',        m1.err,   m2.err,   L.err,   '%10.3f');
fila('Suavidad max|du| (deg)',   m1.dumax, m2.dumax, L.dumax, '%10.2f');
fila('Tiempo hasta el 90 % (s)', m1.t90,   m2.t90,   L.t90,   '%10.2f');
fprintf(' %s\n', repmat('-', 1, 62));
fprintf(' %-26s %10.2f   %10.2f   %s\n', 'Establecimiento +-5% (s)', m1.ts, m2.ts, '(informativo)');
fprintf(' %-26s %10.3f   %10.3f   %s\n', 'Valor final (m)',          m1.yf, m2.yf, '(informativo)');
fprintf('\n');
end


function fila(nombre, a, b, lim, fmt)
% Una fila de la tabla, con OK / NO segun el limite.
sa = marca(a, lim);  sb = marca(b, lim);
fprintf([' %-26s ' fmt ' %s ' fmt ' %s   <= %g\n'], nombre, a, sa, b, sb, lim);
end


function s = marca(valor, lim)
if valor <= lim,  s = 'OK';  else  s = 'NO';  end
end


function banco_estatico(V1, V2, mios)
% Banco de pruebas de la diapositiva 12: entradas estaticas -> giro ordenado.
casos = { 'C1 tipico',            1.0, 1.0 ; ...
          'C2 tipico (caso S5)',  1.6, 0.9 ; ...
          'C3 extremo',           0.2, 2.0 ; ...
          'C4 frontera',          0.9, 1.5 ; ...
          'C5 eco perdido*',      0.0, 1.0 ; ...
          'Ambos lados Cerca',    0.4, 0.4 };

if ~isempty(mios)                      % agrega los casos del equipo
    casos = [casos ; mios];
end

fprintf(' Banco de pruebas estatico (giro ordenado, grados)\n');
fprintf(' %-22s %8s %8s %10s %10s\n', 'Caso', 'Izq(m)', 'Der(m)', 'V1', 'V2');
fprintf(' %s\n', repmat('-', 1, 62));
for i = 1:size(casos, 1)
    dI = casos{i,2};  dD = casos{i,3};
    fprintf(' %-22s %8.1f %8.1f %10.1f %10.1f\n', ...
            casos{i,1}, dI, dD, inferir(dI, dD, V1), inferir(dI, dD, V2));
end
fprintf(' %s\n', repmat('-', 1, 62));

fprintf('\n C4 en detalle - barrido de frontera (derecha fija en 1,5 m)\n');
fprintf(' %-22s', 'Izquierda (m):');  barrido = 0.7:0.1:1.1;
for i = 1:length(barrido),  fprintf('%8.1f', barrido(i));  end
fprintf('\n %-22s', 'V1 (grados):');
for i = 1:length(barrido),  fprintf('%8.1f', inferir(barrido(i), 1.5, V1));  end
fprintf('\n %-22s', 'V2 (grados):');
for i = 1:length(barrido),  fprintf('%8.1f', inferir(barrido(i), 1.5, V2));  end
fprintf('\n Debe cambiar de forma gradual, sin saltos.\n');

fprintf('\n * C5 toma el 0,0 literal. Con bandera de lectura invalida\n');
fprintf('   la salida debe ser 0 grados y la velocidad reducida.\n\n');
end


function graficar(t1, y1, u1, t2, y2, u2, E, L)
naranja = [0.98 0.42 0.21];
verde   = [0.00 0.72 0.66];
gris    = [0.50 0.55 0.60];

figure('Name', 'U2S6 - Antes y despues', 'Color', 'w');

subplot(2,1,1);
plot(t1, y1 - E.r, '-', 'Color', naranja, 'LineWidth', 2); hold on;
plot(t2, y2 - E.r, '-', 'Color', verde,   'LineWidth', 2);
plot([t1(1) t1(end)], [ L.err  L.err], '--', 'Color', gris);
plot([t1(1) t1(end)], [-L.err -L.err], '--', 'Color', gris);
hold off; grid on;
ylabel('Error lateral e(t) = y - r  (m)');
title('Error lateral: cuanto se desvia del centro');
legend('V1 (original)', 'V2 (ajustada)', 'Tolerancia', 'Location', 'SouthEast');

subplot(2,1,2);
plot(t1, u1, '-', 'Color', naranja, 'LineWidth', 2); hold on;
plot(t2, u2, '-', 'Color', verde,   'LineWidth', 2);
hold off; grid on;
xlabel('Tiempo (s)');
ylabel('Orden de giro u(t)  (grados)');
title('Orden de giro: que tan brusco actua el controlador');
legend('V1 (original)', 'V2 (ajustada)', 'Location', 'NorthEast');
end


function exportar_csv(archivo, t, y1, u1, y2, u2)
fid = fopen(archivo, 'w');
fprintf(fid, 't,y_V1,u_V1,y_V2,u_V2\n');
for i = 1:length(t)
    fprintf(fid, '%.3f,%.5f,%.3f,%.5f,%.3f\n', t(i), y1(i), u1(i), y2(i), u2(i));
end
fclose(fid);
fprintf(' Registro exportado a %s\n\n', archivo);
end
