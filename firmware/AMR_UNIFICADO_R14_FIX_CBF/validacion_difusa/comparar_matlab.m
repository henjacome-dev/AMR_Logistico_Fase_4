% Comparación independiente con la configuración original RC25.
% MATLAB + Fuzzy Logic Toolbox; ejecutar desde la carpeta del paquete.
root=fileparts(mfilename('fullpath')); T=readtable(fullfile(root,'referencia_numerica.csv'));
fis=mamfis('Name','RC25_MamdaniV2','AndMethod','min','OrMethod','max','ImplicationMethod','min','AggregationMethod','max','DefuzzificationMethod','centroid');
fis=addInput(fis,[0 100],'Name','distancia');
fis=addMF(fis,'distancia','trapmf',[0 0 20 40],'Name','Cerca');
fis=addMF(fis,'distancia','trimf',[25 45 70],'Name','Media');
fis=addMF(fis,'distancia','trapmf',[55 80 100 100],'Name','Lejos');
fis=addOutput(fis,[8.055624 20.320124],'Name','velocidad');
fis=addMF(fis,'velocidad','trimf',[8.055624 11.121749 14.187874],'Name','LOW');
fis=addMF(fis,'velocidad','trimf',[11.121749 14.187874 17.253999],'Name','MEDIUM');
fis=addMF(fis,'velocidad','trimf',[14.187874 17.253999 20.320124],'Name','HIGH');
fis=addRule(fis,[1 1 1 1;2 2 1 1;3 3 1 1]);
x=min(100,max(0,T.mm./T.alpha10));
matlab_cm_s=evalfis(fis,x,evalfisOptions('NumSamplePoints',10001));
writetable(table(T.id,T.mm,T.alpha10,matlab_cm_s,'VariableNames',{'id','mm','alpha10','matlab_cm_s'}),fullfile(root,'resultados_matlab.csv'));
writeFIS(fis,fullfile(root,'RC25_MamdaniV2.fis'));
disp(table(T.id,T.referencia_cm_s,matlab_cm_s,abs(T.referencia_cm_s-matlab_cm_s)));
