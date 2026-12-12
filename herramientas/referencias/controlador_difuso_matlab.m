%% Controlador difuso Mamdani en MATLAB (Fuzzy Logic Toolbox, R2022b o superior)
% Caso 1: robot movil (distancia -> velocidad)
% Caso 2: brazo robotico (tamano, fragilidad -> fuerza de agarre)
% Automatas y Expertos - Unidad 2 - Sesion 4
clear; clc; close all;

% Resolucion del centroide: por defecto MATLAB usa 101 puntos; con 1001 los
% resultados coinciden con la version de Python (scikit-fuzzy).
opt = evalfisOptions("NumSamplePoints",1001);

%% ---------- Caso 1: robot movil ----------
% Mamdani: AND = min, OR = max, implicacion = min, agregacion = max
robot = mamfis("Name","robot_movil", ...
               "DefuzzificationMethod","centroid");

% Variables
robot = addInput(robot,[0 6],"Name","distancia");     % m
robot = addOutput(robot,[0 1],"Name","velocidad");    % m/s

% Conjuntos de entrada
robot = addMF(robot,"distancia","trimf", [0 0 2],   "Name","Cerca");
robot = addMF(robot,"distancia","trimf", [1 2.5 4], "Name","Media");
robot = addMF(robot,"distancia","trapmf",[3 5 6 6], "Name","Lejos");

% Conjuntos de salida
robot = addMF(robot,"velocidad","trimf",[0 0 0.3],     "Name","Lenta");
robot = addMF(robot,"velocidad","trimf",[0.2 0.5 0.8], "Name","Media");
robot = addMF(robot,"velocidad","trimf",[0.7 1 1],     "Name","Rapida");

% Base de reglas
reglas = [ ...
    "distancia==Cerca => velocidad=Lenta"
    "distancia==Media => velocidad=Media"
    "distancia==Lejos => velocidad=Rapida"];
robot = addRule(robot,reglas);

% Pruebas
distancias = [0.5 1.5 2.5 3.5 5.0];
for d = distancias
    v = evalfis(robot,d,opt);
    fprintf("distancia = %.1f m -> velocidad = %.3f m/s\n",d,v);
end

showrule(robot);   % muestra las reglas en la consola

% Graficas
figure("Name","Robot movil");
subplot(2,1,1); plotmf(robot,"input",1);  title("Entrada: distancia");
subplot(2,1,2); plotmf(robot,"output",1); title("Salida: velocidad");
figure("Name","Superficie robot"); gensurf(robot);

%% ---------- Caso 2: brazo robotico ----------
brazo = mamfis("Name","brazo_clasificador", ...
               "DefuzzificationMethod","centroid");

brazo = addInput(brazo,[0 10],"Name","tamano");        % cm
brazo = addInput(brazo,[0 1], "Name","fragilidad");    % indice
brazo = addOutput(brazo,[0 100],"Name","fuerza");      % %

brazo = addMF(brazo,"tamano","trimf",[0 0 6],   "Name","Pequeno");
brazo = addMF(brazo,"tamano","trimf",[4 10 10], "Name","Grande");

brazo = addMF(brazo,"fragilidad","trimf",[0 0 0.5],      "Name","Baja");
brazo = addMF(brazo,"fragilidad","trimf",[0.25 0.5 0.75],"Name","Media");
brazo = addMF(brazo,"fragilidad","trimf",[0.5 1 1],      "Name","Alta");

brazo = addMF(brazo,"fuerza","trimf",[0 0 50],     "Name","Baja");
brazo = addMF(brazo,"fuerza","trimf",[25 50 75],   "Name","Media");
brazo = addMF(brazo,"fuerza","trimf",[50 100 100], "Name","Alta");

reglas_b = [ ...
    "tamano==Pequeno & fragilidad==Baja => fuerza=Media"
    "tamano==Pequeno & fragilidad==Media => fuerza=Media"
    "tamano==Pequeno & fragilidad==Alta => fuerza=Baja"
    "tamano==Grande & fragilidad==Baja => fuerza=Alta"
    "tamano==Grande & fragilidad==Media => fuerza=Media"
    "tamano==Grande & fragilidad==Alta => fuerza=Baja"];
brazo = addRule(brazo,reglas_b);

% Pruebas: [tamano fragilidad]
casos = [8 0.1; 2 0.1; 5 0.5; 5 0.9; 4.5 0.7];
for k = 1:size(casos,1)
    f = evalfis(brazo,casos(k,:),opt);
    fprintf("tamano = %g cm, fragilidad = %g -> fuerza = %.1f %%\n", ...
            casos(k,1),casos(k,2),f);
end

figure("Name","Brazo robotico");
subplot(3,1,1); plotmf(brazo,"input",1);  title("Entrada: tamano");
subplot(3,1,2); plotmf(brazo,"input",2);  title("Entrada: fragilidad");
subplot(3,1,3); plotmf(brazo,"output",1); title("Salida: fuerza");
figure("Name","Superficie brazo"); gensurf(brazo);

% Para editar visualmente: fuzzyLogicDesigner(robot)
