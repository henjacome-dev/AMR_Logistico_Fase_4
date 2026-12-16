% Script ejecutado en MATLAB Online (basic), sin Fuzzy Logic Toolbox.
id = (1:10)';
mm = [0;200;300;350;450;600;650;800;360;1200];
alpha10 = [10;10;10;10;10;10;10;10;8;12];

x = min(100,max(0,mm./alpha10));
y = linspace(8.055624,20.320124,100001);

tri = @(z,a,b,c) max(0,min((z-a)/(b-a),(c-z)/(c-b)));

low = tri(y,8.055624,11.121749,14.187874);
medium = tri(y,11.121749,14.187874,17.253999);
high = tri(y,14.187874,17.253999,20.320124);

matlab_cm_s = zeros(10,1);

for i = 1:10
    cerca = max(0,min(1,(40-x(i))/20));
    media = tri(x(i),25,45,70);
    lejos = max(0,min(1,(x(i)-55)/25));

    agregado = max(max(min(cerca,low), ...
        min(media,medium)),min(lejos,high));

    matlab_cm_s(i) = trapz(y,y.*agregado)/trapz(y,agregado);
end

metodo = repmat("Mamdani_numerico_MATLAB_base",10,1);
T = table(id,mm,alpha10,matlab_cm_s,metodo);
disp(T)
writetable(T,'resultados_matlab.csv');
