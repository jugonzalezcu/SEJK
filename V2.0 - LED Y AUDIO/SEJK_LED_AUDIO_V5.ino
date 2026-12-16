#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#include <esp_system.h>
#include <math.h>
#include <Preferences.h>
#include "sejk_sprite.h"

// SEJK OS 3.5 + JULICK PERSONALIZADO | ESP32-2432S028 | 240x320
// Mantener el mismo ajuste de inversion que funciono en OS 2.3.
#define INVERT_COLORS false
// En algunos paneles CYD rojo y azul salen intercambiados.
// 1 corrige solamente los colores del personaje; 0 deja el original del archivo.
#define JULICK_FIX_BLUE 1
#define LED_PIN 22
#define TOUCH_CS 33
#define TOUCH_IRQ 36
#define TOUCH_CLK 25
#define TOUCH_MISO 39
#define TOUCH_MOSI 32
#define TOUCH_X_MIN 247
#define TOUCH_X_MAX 3744
#define TOUCH_Y_MIN 175
#define TOUCH_Y_MAX 3702

TFT_eSPI tft;
SPIClass touchSPI(HSPI);
XPT2046_Touchscreen touch(TOUCH_CS, TOUCH_IRQ);

const uint16_t BG=0x1082, CARD=0x2145, CARD2=0x2968;
const uint16_t ACCENT=0x6F1B, WHITE_C=0xFFFF, MUTED=0x9CF3;
const uint16_t TRACK=0x39C9, GREEN_C=0x366C, RED_C=0xB186, GOLD=0xEE4F;

enum Screen {NAME_ENTRY, WELCOME, HOME, SUBJECTS, QUIZ, DONE, FOCUS, SCHEDULE, PROGRESS, MEMORY, MEMORY_BALL, MEMORY_TECH};
Screen screen=NAME_ENTRY;
String studentName="";   // Solo en RAM: se borra al apagar o reiniciar
bool changingName=false;
Preferences memoryStore;
enum Subject {ALGEBRA, PHYSICS, CHEMISTRY, CALCULUS};
Subject subject=ALGEBRA;
const char* subjectNames[]={"ALGEBRA","FISICA","QUIMICA","CALCULO"};

struct Exercise {
  String title, question, detail, hint, explanation;
  String options[4];
  int correct;
};
Exercise ex;
int stepIndex=0, chosen=-1, wrongAttempts=0;
bool solved=false, showHint=false;
uint32_t correctCount=0, finishedQuizzes=0, mistakes=0;
const uint32_t DURATION=1500;
uint32_t remaining=DURATION, sessions=0;
bool running=false, wasTouching=false;
unsigned long lastTick=0, lastTouchTime=0;
unsigned long lastTipMillis=0, lastBallDraw=0, ballStart=0;
bool ballRunning=false;
int tipIndex=0, techniqueIndex=0;
// Consejos alternan al entrar en Inicio y cada 30 segundos mientras se ve.
const char* studyTips[] = {
  "Recuerda sin mirar tus apuntes.",
  "Repasa hoy, manana y en una semana.",
  "Explica un concepto con tus palabras.",
  "Alterna problemas de temas distintos.",
  "Haz una pregunta antes de releer.",
  "Toma pausas breves para descansar.",
  "Divide un tema en partes pequenas.",
  "Comprueba tus errores y corrigelos."
};
const int STUDY_TIP_COUNT=sizeof(studyTips)/sizeof(studyTips[0]);

const char* techniqueNames[] = {
  "RECUPERACION ACTIVA", "REPETICION ESPACIADA",
  "METODO FEYNMAN", "ASOCIACIONES", "FRAGMENTACION"
};
const char* techniqueDetails[] = {
  "Cierra el cuaderno y di 3 ideas sin mirar.",
  "Repasa hoy, despues y otra vez mas tarde.",
  "Explica el tema como a un principiante.",
  "Une una idea nueva con una imagen conocida.",
  "Agrupa datos en bloques pequenos."
};
const int TECH_COUNT=sizeof(techniqueNames)/sizeof(techniqueNames[0]);

void label(const String &s,int x,int y,int font,uint16_t fg,uint16_t bg){
  tft.setTextDatum(TL_DATUM);tft.setTextColor(fg,bg);tft.drawString(s,x,y,font);
}
void centered(const String &s,int x,int y,int font,uint16_t fg,uint16_t bg){
  tft.setTextDatum(MC_DATUM);tft.setTextColor(fg,bg);tft.drawString(s,x,y,font);
}
void panel(int x,int y,int w,int h,uint16_t color=CARD){tft.fillRoundRect(x,y,w,h,10,color);}
void button(int x,int y,int w,int h,const String &s,uint16_t bg=CARD2,uint16_t fg=WHITE_C){
  tft.fillRoundRect(x,y,w,h,7,bg);centered(s,x+w/2,y+h/2,2,fg,bg);
}
void header(const String &s){
  tft.fillScreen(BG);label("SEJK.",12,9,4,ACCENT,BG);
  label("OS 3.5",187,17,1,MUTED,BG);label(s,12,49,2,WHITE_C,BG);
}
bool hit(int x,int y,int a,int b,int w,int h){return x>=a&&x<a+w&&y>=b&&y<b+h;}

// Dibujar sprite con color clave transparente, escalado sin suavizado.
// Los pixeles transparentes NO se dibujan; no aparece fondo blanco.
void drawCharacter(int x,int y,int scale){
  for(int sy=0;sy<SEJK_SPRITE_H;sy++){
    for(int sx=0;sx<SEJK_SPRITE_W;sx++){
      uint16_t c=pgm_read_word(&sejkSprite[sy*SEJK_SPRITE_W+sx]);
      if(c!=SEJK_SPRITE_KEY){
        // En la pantalla del usuario el traje y corbata aparecian azules.
        // Intercambio R y B del sprite solamente; conserva colores del menu.
        if(JULICK_FIX_BLUE){
          c=((c & 0x001F)<<11) | (c & 0x07E0) | ((c & 0xF800)>>11);
        }
        tft.fillRect(x+sx*scale,y+sy*scale,scale,scale,c);
      }
    }
  }
}

// Texto con ajuste por ancho real de los pixeles (font 1).
void wrappedText(String msg,int x,int y,int width,int maxLines,uint16_t color,uint16_t bg){
  msg.trim();
  for(int line=0;line<maxLines && msg.length();line++){
    int cut=msg.length();
    while(cut>1 && tft.textWidth(msg.substring(0,cut),1)>width)cut--;
    if(cut<(int)msg.length()){
      int p=msg.lastIndexOf(' ',cut);
      if(p>0)cut=p;
    }
    String part=msg.substring(0,cut);
    part.trim();
    label(part,x,y+line*11,1,color,bg);
    msg=msg.substring(cut);
    msg.trim();
  }
}

// Caja de dialogo pixel; el personaje queda a la derecha.
void tutor(const String &message){
  if(screen==QUIZ){
    // Respuestas terminan en Y=199. El tutor comienza debajo.
    tft.fillRoundRect(12,208,132,72,7,CARD2);
    tft.drawRoundRect(12,208,132,72,7,ACCENT);
    tft.fillTriangle(143,231,153,239,143,246,CARD2);
    label("JULICK DICE:",19,215,1,ACCENT,CARD2);
    wrappedText(message,19,230,115,4,WHITE_C,CARD2);
    drawCharacter(151,200,2); // 88x88; pies hasta Y287
  } else {
    // Tutor compacto para no cubrir botones del menu de materias.
    panel(12,224,216,55,CARD2);
    drawCharacter(17,229,1); // 44x44
    label("JULICK DICE:",68,231,1,ACCENT,CARD2);
    wrappedText(message,68,245,151,3,WHITE_C,CARD2);
  }
}

// Simbolos minimalistas dibujados directamente (sin fuentes externas).
void subjectIcon(int id,int cx,int cy,uint16_t c,uint16_t bg){
  if(id==0){
    centered("x",cx-4,cy,4,c,bg);
    centered("2",cx+12,cy-9,1,c,bg);
  }else if(id==1){
    tft.drawCircle(cx,cy,3,c);
    tft.drawEllipse(cx,cy,21,8,c);
    tft.drawEllipse(cx,cy,8,20,c);
    tft.fillCircle(cx,cy,3,c);
  }else if(id==2){
    tft.drawLine(cx-5,cy-18,cx+5,cy-18,c);
    tft.drawLine(cx-2,cy-18,cx-2,cy-5,c);
    tft.drawLine(cx+2,cy-18,cx+2,cy-5,c);
    tft.drawLine(cx-2,cy-5,cx-14,cy+13,c);
    tft.drawLine(cx+2,cy-5,cx+14,cy+13,c);
    tft.drawLine(cx-14,cy+13,cx+14,cy+13,c);
    tft.drawFastHLine(cx-8,cy+5,16,c);
  }else{
    centered("f'(x)",cx,cy,2,c,bg);
  }
}

// Teclado tactil: 7 columnas x 4 filas, botones de 29x29.
// El nombre se conserva solo durante la sesion actual.
void showHome();
void showWelcome();

const char* NAME_KEYS[4] = {
  "ABCDEFG", "HIJKLMN", "OPQRSTU", "VWXYZ<*"
};

void showNameEntry(){
  screen=NAME_ENTRY;
  tft.fillScreen(BG);
  label("SEJK.",12,9,4,ACCENT,BG);
  label("JULICK QUIERE CONOCERTE",12,49,2,WHITE_C,BG);
  panel(12,79,216,57,CARD2);
  label("COMO TE LLAMAS?",21,86,2,ACCENT,CARD2);
  // Zona de nombre con un guion que sugiere escritura.
  tft.fillRoundRect(19,109,202,23,5,CARD);
  centered(studentName.length()?studentName+"_":"TU NOMBRE_",120,120,2,WHITE_C,CARD);

  for(int row=0;row<4;row++){
    for(int col=0;col<7;col++){
      int x=8+32*col, y=145+32*row;
      char c=NAME_KEYS[row][col];
      String textKey;
      uint16_t fill=CARD2, fg=WHITE_C;
      if(c=='<'){textKey="DEL";fill=0x49AA;}
      else if(c=='*'){textKey="OK";fill=ACCENT;fg=BG;}
      else textKey=String(c);
      tft.fillRoundRect(x,y,29,29,5,fill);
      centered(textKey,x+14,y+14,c=='<'?1:2,fg,fill);
    }
  }
  label("MAXIMO 10 LETRAS",12,283,1,MUTED,BG);
  label("TU NOMBRE SE BORRA AL APAGAR",12,297,1,MUTED,BG);
}

void nameKeyPress(int x,int y){
  if(y<145 || y>=273)return;
  int col=(x-8)/32, row=(y-145)/32;
  if(x<8 || col<0 || col>6 || row<0 || row>3)return;
  if((x-8)%32 >=29 || (y-145)%32 >=29)return;
  char key=NAME_KEYS[row][col];
  if(key=='<'){
    if(studentName.length())studentName.remove(studentName.length()-1);
    showNameEntry();
  }else if(key=='*'){
    if(!studentName.length())return;
    bool returnHome=changingName;
    changingName=false;
    if(returnHome)showHome();
    else showWelcome();
  }else if(studentName.length()<10){
    studentName+=key;
    showNameEntry();
  }
}

void showWelcome(){
  screen=WELCOME;
  tft.fillScreen(BG);
  label("SEJK.",12,13,4,ACCENT,BG);
  label("TU ASISTENTE DE ESTUDIO",12,51,1,MUTED,BG);
  // Personaje protagonista y bienvenida conversacional.
  tft.fillRoundRect(12,113,128,99,9,CARD2);
  tft.drawRoundRect(12,113,128,99,9,ACCENT);
  tft.fillTriangle(139,144,151,153,139,162,CARD2);
  label("HOLA!",20,125,2,ACCENT,CARD2);
  wrappedText("Hola, "+studentName+"! Soy Julick. Vamos a estudiar!",20,151,112,4,WHITE_C,CARD2);
  drawCharacter(148,112,2);
  centered("LISTO PARA APRENDER?",120,240,2,WHITE_C,BG);
  button(12,267,216,39,"EMPECEMOS!",ACCENT,BG);
}

void optionsFromNumbers(int correct,int a,int b,int c){
  int v[4]={correct,a,b,c};
  // Guaranteed distinct, positive distractors for integer-answer exercises.
  for(int i=1;i<4;i++){
    bool clash=true;
    while(clash){
      clash=v[i]<0;
      for(int j=0;j<i;j++) if(v[i]==v[j]) clash=true;
      if(clash) v[i]++;
    }
  }
  for(int i=3;i>0;i--){int j=random(i+1);int tmp=v[i];v[i]=v[j];v[j]=tmp;}
  for(int i=0;i<4;i++){
    ex.options[i]=String(v[i]);
    if(v[i]==correct) ex.correct=i;
  }
}
void optionsFromStrings(String correct,String a,String b,String c){
  String v[4]={correct,a,b,c};
  for(int i=1;i<4;i++){
    bool clash=true;
    while(clash){
      clash=false;
      for(int j=0;j<i;j++) if(v[i]==v[j]) clash=true;
      if(clash) v[i]+="*";
    }
  }
  for(int i=3;i>0;i--){int j=random(i+1);String tmp=v[i];v[i]=v[j];v[j]=tmp;}
  for(int i=0;i<4;i++){
    ex.options[i]=v[i];if(v[i]==correct)ex.correct=i;
  }
}
String signedNumber(int n){return n<0?" - "+String(-n):" + "+String(n);}

void makeAlgebra(){
  int x=random(2,10),a=random(2,7),b=random(1,10);
  ex.title="ALGEBRA";
  switch(stepIndex){
    case 0:{
      int p=random(2,18),q=random(2,18);
      ex.question=String(p)+" + "+String(q)+" = ?";
      ex.detail="OPERACIONES";
      ex.hint="Suma las dos cantidades.";
      ex.explanation=String(p)+" + "+String(q)+" = "+String(p+q);
      optionsFromNumbers(p+q,p+q-2,p+q+1,p+q+3);break;
    }
    case 1:{
      ex.question="x + "+String(b)+" = "+String(x+b);
      ex.detail="DESPEJE";
      ex.hint="Resta "+String(b)+" en ambos lados.";
      ex.explanation="x = "+String(x+b)+" - "+String(b)+" = "+String(x);
      optionsFromNumbers(x,x-1,x+1,x+2);break;
    }
    case 2:{
      ex.question=String(a)+"x = "+String(a*x);
      ex.detail="ECUACION LINEAL";
      ex.hint="Divide entre "+String(a)+".";
      ex.explanation="x = "+String(a*x)+" / "+String(a)+" = "+String(x);
      optionsFromNumbers(x,x-1,x+1,x+3);break;
    }
    case 3:{
      int c=a*x+b;
      ex.question=String(a)+"x + "+String(b)+" = "+String(c);
      ex.detail="DOS OPERACIONES";
      ex.hint="Resta "+String(b)+" y divide entre "+String(a)+".";
      ex.explanation=String(a)+"x = "+String(c-b)+"; x = "+String(x);
      optionsFromNumbers(x,x-1,x+1,x+2);break;
    }
    default:{
      int r1=random(1,6),r2=random(1,6);
      while(r2==r1)r2=random(1,6);
      int s=r1+r2,p=r1*r2;
      ex.question="x^2 - "+String(s)+"x + "+String(p)+"=0";
      ex.detail="FACTORIZACION";
      ex.hint="Busca dos raices que sumen "+String(s)+".";
      ex.explanation="Raices: "+String(min(r1,r2))+" y "+String(max(r1,r2));
      String right=String(min(r1,r2))+","+String(max(r1,r2));
      optionsFromStrings(right,
        String(-max(r1,r2))+","+String(-min(r1,r2)),
        String(min(r1,r2))+","+String(max(r1,r2)+1),
        String(min(r1,r2)+1)+","+String(max(r1,r2)+2));
      break;
    }
  }
}
void makePhysics(){
  ex.title="FISICA";
  int a=random(2,10),b=random(2,9);
  switch(stepIndex){
    case 0:{
      ex.question="d="+String(a*b)+"m, t="+String(b)+"s";
      ex.detail="VELOCIDAD (m/s)";
      ex.hint="v = distancia / tiempo.";
      ex.explanation="v = "+String(a*b)+"/"+String(b)+" = "+String(a);
      optionsFromNumbers(a,a-1,a+1,a+2);break;
    }
    case 1:{
      ex.question="v="+String(a)+"m/s, t="+String(b)+"s";
      ex.detail="DISTANCIA (m)";
      ex.hint="d = velocidad x tiempo.";
      ex.explanation="d = "+String(a)+" x "+String(b)+" = "+String(a*b);
      optionsFromNumbers(a*b,a*b-b,a*b+b,a*b+2);break;
    }
    case 2:{
      ex.question="m="+String(a)+"kg, a="+String(b)+"m/s2";
      ex.detail="FUERZA (N)";
      ex.hint="Segunda ley: F = m x a.";
      ex.explanation="F = "+String(a)+" x "+String(b)+" = "+String(a*b)+" N";
      optionsFromNumbers(a*b,a+b,a*b+b,a*b+2);break;
    }
    case 3:{
      ex.question="F="+String(a)+"N, d="+String(b)+"m";
      ex.detail="TRABAJO (J)";
      ex.hint="F paralela: W = F x d.";
      ex.explanation="W = "+String(a)+" x "+String(b)+" = "+String(a*b)+" J";
      optionsFromNumbers(a*b,a+b,a*b-b,a*b+3);break;
    }
    default:{
      ex.question="m="+String(a)+"kg, h="+String(b)+"m";
      ex.detail="ENERGIA POTENCIAL (J)";
      ex.hint="Usa Ep=mgh; toma g=10.";
      ex.explanation="Ep="+String(a)+"x10x"+String(b)+"="+String(a*b*10);
      optionsFromNumbers(a*b*10,a*b,a*b*10+10,a*b*10-10);break;
    }
  }
}
void makeChemistry(){
  ex.title="QUIMICA";
  int a=random(2,10),b=random(2,8);
  switch(stepIndex){
    case 0:{
      ex.question="Z = "+String(a+b);
      ex.detail="PROTONES (ATOMO NEUTRO)";
      ex.hint="Numero atomico Z = protones.";
      ex.explanation="Protones = Z = "+String(a+b);
      optionsFromNumbers(a+b,a+b-1,a+b+1,a+b+2);break;
    }
    case 1:{
      ex.question="Z="+String(a)+", A="+String(a+b);
      ex.detail="NEUTRONES";
      ex.hint="Neutrones = A - Z.";
      ex.explanation="n = "+String(a+b)+" - "+String(a)+" = "+String(b);
      optionsFromNumbers(b,b-1,b+1,b+2);break;
    }
    case 2:{
      ex.question="m="+String(a*b)+"g, M="+String(b)+"g/mol";
      ex.detail="CANTIDAD (mol)";
      ex.hint="n = masa / masa molar.";
      ex.explanation="n = "+String(a*b)+"/"+String(b)+" = "+String(a)+" mol";
      optionsFromNumbers(a,a-1,a+1,a+2);break;
    }
    case 3:{
      // Concentracion molar con resultado entero.
      int concentration=random(1,6), volume=random(2,6);
      ex.question="n="+String(concentration*volume)+"mol, V="+String(volume)+"L";
      ex.detail="CONCENTRACION (mol/L)";
      ex.hint="C = moles / volumen.";
      ex.explanation="C = "+String(concentration*volume)+"/"+String(volume)+" = "+String(concentration);
      optionsFromNumbers(concentration,concentration-1,concentration+1,concentration+2);break;
    }
    default:{
      int coefficient=random(2,6);
      ex.question=String(coefficient)+" H2O: atomos H?";
      ex.detail="ESTEQUIOMETRIA BASICA";
      ex.hint="Cada H2O contiene 2 H.";
      ex.explanation="H = "+String(coefficient)+" x 2 = "+String(coefficient*2);
      optionsFromNumbers(coefficient*2,coefficient,coefficient*2+1,coefficient*2+2);break;
    }
  }
}
void makeCalculus(){
  ex.title="CALCULO";
  int a=random(2,9),b=random(2,8);
  switch(stepIndex){
    case 0:{
      ex.question="f(x)="+String(a)+"x + "+String(b);
      ex.detail="EVALUA f(2)";
      ex.hint="Sustituye x por 2.";
      ex.explanation="f(2)="+String(a)+"x2+"+String(b)+"="+String(2*a+b);
      optionsFromNumbers(2*a+b,2*a+b-1,2*a+b+1,2*a+b+2);break;
    }
    case 1:{
      ex.question="lim ("+String(a)+"x+"+String(b)+")";
      ex.detail="x TIENDE A 2";
      ex.hint="Es continua: sustituye x=2.";
      ex.explanation="Limite = "+String(a)+"x2+"+String(b)+"="+String(2*a+b);
      optionsFromNumbers(2*a+b,2*a+b-1,2*a+b+1,2*a+b+2);break;
    }
    case 2:{
      ex.question="f(x)="+String(a)+"x^2";
      ex.detail="CALCULA f'(1)";
      ex.hint="Deriva: f'(x)=2ax.";
      ex.explanation="f'(1)="+String(2*a)+"x1="+String(2*a);
      optionsFromNumbers(2*a,a,2*a+1,2*a+2);break;
    }
    case 3:{
      ex.question="lim (x^2-"+String(a*a)+")/(x-"+String(a)+")";
      ex.detail="x TIENDE A "+String(a);
      ex.hint="Factoriza: (x-a)(x+a).";
      ex.explanation="Queda x+"+String(a)+"; vale "+String(2*a);
      optionsFromNumbers(2*a,a,2*a-1,2*a+2);break;
    }
    default:{
      ex.question="f(x)="+String(a)+"x^3";
      ex.detail="CALCULA f'(2)";
      ex.hint="Deriva: f'(x)=3ax^2.";
      ex.explanation="f'(2)=3x"+String(a)+"x4="+String(12*a);
      optionsFromNumbers(12*a,6*a,12*a-2,12*a+2);break;
    }
  }
}

void newExercise(){
  chosen=-1;solved=false;showHint=false;wrongAttempts=0;
  if(subject==ALGEBRA)makeAlgebra();
  else if(subject==PHYSICS)makePhysics();
  else if(subject==CHEMISTRY)makeChemistry();
  else makeCalculus();
  Serial.println(ex.title+" / "+ex.question);
}

void nextStudyTip(){
  int next=random(STUDY_TIP_COUNT);
  if(STUDY_TIP_COUNT>1 && next==tipIndex)next=(next+1)%STUDY_TIP_COUNT;
  tipIndex=next;
}
void drawHomeTip(){
  panel(12,111,216,51,CARD2);
  label("JULICK TE ACONSEJA",19,116,1,ACCENT,CARD2);
  wrappedText(String(studyTips[tipIndex]),19,130,155,3,WHITE_C,CARD2);
  drawCharacter(182,114,1);  // avatar 44x44
  lastTipMillis=millis();
}
void showHome(){
  screen=HOME;header("TU ESPACIO DE ESTUDIO");
  // El saludo abre el teclado si se toca (cambiar nombre).
  String greeting="Hola, "+studentName+".";
  int greetingFont=tft.textWidth(greeting,4)>216?2:4;
  label(greeting,12,76,greetingFont,WHITE_C,BG);
  nextStudyTip();drawHomeTip();
  panel(12,171,216,63);
  label("FOCUS SESSION",24,177,2,ACCENT,CARD);
  centered("25:00",120,200,4,WHITE_C,CARD);
  button(22,211,196,20,"ABRIR POMODORO",ACCENT,BG);
  button(12,243,104,29,"MATERIAS");
  button(124,243,104,29,"MEMORIA");
  button(12,282,104,29,"HORARIO");
  button(124,282,104,29,"PROGRESO");
}
void showSubjects(){
  screen=SUBJECTS;header("MIS MATERIAS");
  const uint16_t colors[]={ACCENT,0xAD7F,GOLD,0x7E76};
  // Cuatro tarjetas 2x2, enteras y tactiles, sobre el tutor.
  for(int i=0;i<4;i++){
    int x=12+(i%2)*112;
    int y=79+(i/2)*70;
    panel(x,y,104,64,CARD);
    subjectIcon(i,x+52,y+22,colors[i],CARD);
    centered(subjectNames[i],x+52,y+48,2,WHITE_C,CARD);
  }
  tutor("Elige una materia. Yo te ayudo!");
  button(12,286,216,29,"< VOLVER");
}
void showQuiz(){
  screen=QUIZ;header(ex.title);
  label("EJERCICIO "+String(stepIndex+1)+" / 5",12,74,2,ACCENT,BG);
  for(int i=0;i<5;i++)tft.fillRoundRect(12+i*45,100,39,5,2,i<=stepIndex?ACCENT:CARD2);
  panel(12,112,216,42);
  centered(ex.question,120,128,tft.textWidth(ex.question,2)>202?1:2,WHITE_C,CARD);
  centered(ex.detail,120,145,1,MUTED,CARD);
  for(int i=0;i<4;i++){
    int x=12+(i%2)*112,y=155+(i/2)*23;
    uint16_t color=CARD2;
    if(solved && i==ex.correct)color=GREEN_C;
    else if(i==chosen && !solved)color=RED_C;
    button(x,y,104,21,String((char)('A'+i))+". "+ex.options[i],color);
  }
  String msg="Toca PISTA si necesitas ayuda.";
  if(showHint)msg=ex.hint;
  if(chosen>=0 && !solved)msg="Casi! " + ex.hint;
  if(solved)msg=ex.explanation;
  tutor(msg);
  button(12,292,104,26,solved?"SIGUIENTE":"PISTA",ACCENT,BG);
  button(124,292,104,26,"VOLVER");
}
void showDone(){
  screen=DONE;header("MODULO COMPLETADO");
  panel(12,92,216,126);
  centered("EXCELENTE!",120,126,4,ACCENT,CARD);
  centered("5 EJERCICIOS LISTOS",120,165,2,WHITE_C,CARD);
  centered(subjectNames[subject],120,192,2,MUTED,CARD);
  tutor("Buen trabajo! Sigue aprendiendo.");
  button(12,284,104,31,"OTRO RETO",ACCENT,BG);
  button(124,284,104,31,"MATERIAS");
}
void drawTimer(){
  char buf[8];snprintf(buf,sizeof(buf),"%02lu:%02lu",(unsigned long)(remaining/60),(unsigned long)(remaining%60));
  tft.fillRect(70,136,100,48,CARD);
  centered(buf,120,157,4,WHITE_C,CARD);
}
void drawRing(){
  float progress=1.0f-(float)remaining/DURATION;
  for(int i=0;i<120;i++){
    float a=(-90+i*3)*DEG_TO_RAD;
    tft.drawLine(120+cosf(a)*56,164+sinf(a)*56,
      120+cosf(a)*63,164+sinf(a)*63,i<progress*120?ACCENT:TRACK);
  }
}
void showFocus(){
  screen=FOCUS;header("POMODORO");panel(12,84,216,156);
  tft.fillCircle(120,164,66,CARD);drawRing();drawTimer();
  button(12,249,104,28,running?"PAUSAR":"INICIAR",ACCENT,BG);
  button(124,249,104,28,"REINICIAR");
  button(12,287,216,28,"< VOLVER");
}
void showInfo(){screen=SCHEDULE;header("HORARIO");panel(12,100,216,140);
  centered("PROXIMAMENTE",120,166,2,WHITE_C,CARD);
  button(12,287,216,28,"< VOLVER");}
void showProgress(){screen=PROGRESS;header("MI PROGRESO");panel(12,90,216,178);
  label("POMODOROS",25,105,2,MUTED,CARD);
  centered(String(sessions),120,136,4,ACCENT,CARD);
  label("EJERCICIOS CORRECTOS",25,160,2,MUTED,CARD);
  centered(String(correctCount),120,190,4,ACCENT,CARD);
  label("MODULOS COMPLETADOS: "+String(finishedQuizzes),25,232,1,MUTED,CARD);
  button(12,287,216,28,"< VOLVER");}

// ================== MEMORIZACION ==================
void showMemory(){
  screen=MEMORY;header("MEMORIZACION");
  panel(12,81,216,66);
  tft.fillCircle(38,112,13,ACCENT);
  label("BOLITA DE ENFOQUE",64,92,2,WHITE_C,CARD);
  label("Respiracion guiada",64,119,1,MUTED,CARD);
  panel(12,155,216,61);
  centered("->",36,181,4,GOLD,CARD);
  label("TECNICAS",64,164,2,WHITE_C,CARD);
  label("5 metodos con ejemplos",64,190,1,MUTED,CARD);
  tutor("Elige una herramienta de estudio.");
  button(12,286,216,29,"< VOLVER");
}

// La bolita es una pausa de respiracion/atencion, NO una prueba de memoria.
void drawBallFrame(){
  if(screen!=MEMORY_BALL)return;
  const unsigned long HALF=4000;
  unsigned long elapsed=millis()-ballStart;
  unsigned long phase=elapsed%(HALF*2);
  float fraction=(phase<HALF)?phase/(float)HALF:(2*HALF-phase)/(float)HALF;
  int radius=17+(int)(fraction*19);
  if(ballRunning) analogWrite(LED_PIN,(int)(fraction*255));
  tft.fillRect(29,101,182,124,CARD);
  tft.drawCircle(120,162,40,TRACK);
  tft.fillCircle(120,162,radius,ACCENT);
  centered(phase<HALF?"INHALA":"EXHALA",120,217,2,WHITE_C,CARD);
  lastBallDraw=millis();
}
void showBall(){
  screen=MEMORY_BALL;header("BOLITA DE ENFOQUE");
  panel(12,84,216,158);
  centered("Sigue el ritmo de la bolita",120,96,1,MUTED,CARD);
  drawBallFrame();
  button(12,252,104,28,ballRunning?"PAUSAR":"INICIAR",ACCENT,BG);
  button(124,252,104,28,"REINICIAR");
  button(12,289,216,27,"< VOLVER");
}
void showTechnique(){
  screen=MEMORY_TECH;header("TECNICAS DE ESTUDIO");
  label("TECNICA "+String(techniqueIndex+1)+" / "+String(TECH_COUNT),12,75,2,ACCENT,BG);
  panel(12,105,216,110);
  label("->",20,119,4,GOLD,CARD);
  wrappedText(String(techniqueNames[techniqueIndex]),68,115,150,2,ACCENT,CARD);
  wrappedText(String(techniqueDetails[techniqueIndex]),23,161,190,3,WHITE_C,CARD);
  tutor("Prueba la tecnica con un tema real.");
  button(12,286,68,30,"ANTERIOR",CARD2);
  button(86,286,68,30,"SIG.",ACCENT,BG);
  button(160,286,68,30,"VOLVER",CARD2);
}

bool readTouch(int &x,int &y){
  if(!touch.touched())return false;
  long sx=0,sy=0;int n=0;
  for(int i=0;i<5;i++){
    TS_Point p=touch.getPoint();
    if(p.z>100 && p.x>100 && p.x<4000 && p.y>100 && p.y<4000){sx+=p.x;sy+=p.y;n++;}
    delay(2);
  }
  if(n<3)return false;
  x=constrain(map(sx/n,TOUCH_X_MIN,TOUCH_X_MAX,0,239),0,239);
  y=constrain(map(sy/n,TOUCH_Y_MIN,TOUCH_Y_MAX,0,319),0,319);
  return true;
}
void startSubject(Subject s){subject=s;stepIndex=0;newExercise();showQuiz();}
void handleTouch(int x,int y){
  Serial.printf("TOUCH X=%d Y=%d\n",x,y);
  if(screen==NAME_ENTRY){
    nameKeyPress(x,y);
  }else if(screen==WELCOME){
    if(hit(x,y,12,267,216,39))showHome();
  }else if(screen==HOME){
    if(hit(x,y,12,69,216,40)){
      changingName=true;showNameEntry();
    }
    else if(hit(x,y,12,171,216,63))showFocus();
    else if(hit(x,y,12,243,104,29))showSubjects();
    else if(hit(x,y,124,243,104,29))showMemory();
    else if(hit(x,y,12,282,104,29))showInfo();
    else if(hit(x,y,124,282,104,29))showProgress();
  }else if(screen==MEMORY){
    if(hit(x,y,12,81,216,66)){
      ballRunning=false;ballStart=millis();showBall();
    }else if(hit(x,y,12,155,216,61)){
      techniqueIndex=0;showTechnique();
    }else if(hit(x,y,12,286,216,29))showHome();
  }else if(screen==MEMORY_BALL){
    if(hit(x,y,12,252,104,28)){
      ballRunning=!ballRunning;
      if(ballRunning)ballStart=millis();
      showBall();
    }else if(hit(x,y,124,252,104,28)){
      ballStart=millis();showBall();
    }else if(hit(x,y,12,289,216,27)){
      ballRunning=false;showMemory();
    }
  }else if(screen==MEMORY_TECH){
    if(hit(x,y,12,286,68,30)){
      techniqueIndex=(techniqueIndex+TECH_COUNT-1)%TECH_COUNT;
      showTechnique();
    }else if(hit(x,y,86,286,68,30)){
      techniqueIndex=(techniqueIndex+1)%TECH_COUNT;
      showTechnique();
    }else if(hit(x,y,160,286,68,30))showMemory();
  }else if(screen==SUBJECTS){
    for(int i=0;i<4;i++)if(hit(x,y,12+(i%2)*112,79+(i/2)*70,104,64)){
      startSubject((Subject)i);return;
    }
    if(hit(x,y,12,286,216,29))showHome();
  }else if(screen==QUIZ){
    if(!solved){
      for(int i=0;i<4;i++){
        int bx=12+(i%2)*112,by=155+(i/2)*23;
        if(hit(x,y,bx,by,104,21)){
          chosen=i;
          if(i==ex.correct){solved=true;correctCount++;}
          else{wrongAttempts++;mistakes++;showHint=true;}
          showQuiz();return;
        }
      }
    }
    if(hit(x,y,12,292,104,26)){
      if(solved){
        if(stepIndex==4){finishedQuizzes++;showDone();}
        else{stepIndex++;newExercise();showQuiz();}
      }else{showHint=true;showQuiz();}
    }else if(hit(x,y,124,292,104,26))showSubjects();
  }else if(screen==DONE){
    if(hit(x,y,12,284,104,31))startSubject(subject);
    else if(hit(x,y,124,284,104,31))showSubjects();
  }else if(screen==FOCUS){
    if(hit(x,y,12,249,104,28)){running=!running;lastTick=millis();showFocus();}
    else if(hit(x,y,124,249,104,28)){running=false;remaining=DURATION;showFocus();}
    else if(hit(x,y,12,287,216,28))showHome();
  }else if(hit(x,y,12,287,216,28))showHome();
}
// Audio de inicio: DAC2 del ESP32, volumen inicial bajo.
#define AUDIO_PIN 26
static void startupMelody() {
  const uint16_t notes[] = {330, 494, 659, 880, 1175, 880, 1109, 831, 622, 831, 740, 554, 415, 554, 587, 784, 1047, 1397, 1865, 1397, 1047, 1760, 1319, 988, 1661, 262};
  const uint16_t durations[] = {115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 115, 275, 650};
  const uint32_t sampleUs = 125; // 8 kHz
  dacWrite(AUDIO_PIN, 128);
  delay(20);
  for (int n = 0; n < sizeof(notes) / sizeof(notes[0]); ++n) {
    uint32_t count = durations[n] * 8UL;
    uint32_t next = micros();
    for (uint32_t i = 0; i < count; ++i) {
      float envelope = fminf(1.0f, fminf(i / 64.0f, (count - 1 - i) / 64.0f));
      float wave = sinf(6.2831853f * notes[n] * i / 8000.0f);
      dacWrite(AUDIO_PIN, (uint8_t)(128 + 8 * envelope * wave));
      next += sampleUs;
      while ((int32_t)(micros() - next) < 0) { delayMicroseconds(1); }
    }
    dacWrite(AUDIO_PIN, 128);
    delay(10);
  }
  dacDisable(AUDIO_PIN);
}

void setup(){
  Serial.begin(115200);
  pinMode(LED_PIN,OUTPUT);
  analogWrite(LED_PIN,0);
  memoryStore.begin("sejk",false);
  sessions=memoryStore.getUInt("sesiones",0);
  pinMode(21,OUTPUT);digitalWrite(21,HIGH);
  tft.init();tft.setRotation(0);tft.invertDisplay(INVERT_COLORS);
  touchSPI.begin(TOUCH_CLK,TOUCH_MISO,TOUCH_MOSI,TOUCH_CS);
  touch.begin(touchSPI);touch.setRotation(0);
  randomSeed(esp_random());
  tft.fillScreen(BG);centered("SEJK.",120,140,4,ACCENT,BG);startupMelody();delay(500);
  showNameEntry();
}
void loop(){
  int x,y;bool touching=readTouch(x,y);
  if(touching&&!wasTouching&&millis()-lastTouchTime>180){
    wasTouching=true;lastTouchTime=millis();handleTouch(x,y);
  }
  if(!touching)wasTouching=false;
  // Consejo nuevo cada 30 segundos, solo en Inicio.
  if(screen==HOME && millis()-lastTipMillis>=30000UL){
    nextStudyTip();drawHomeTip();
  }
  // Animacion limitada a ~15 FPS para no saturar el bus SPI.
  if(screen==MEMORY_BALL && ballRunning && millis()-lastBallDraw>=70UL){
    drawBallFrame();
  }
  if(running&&remaining>0){
    unsigned long now=millis();
    if(now-lastTick>=1000){
      unsigned long elapsed=(now-lastTick)/1000;
      lastTick+=elapsed*1000;
      if(elapsed>=remaining)remaining=0;else remaining-=elapsed;
      if(screen==FOCUS){drawTimer();drawRing();}
      if(remaining==0){running=false;sessions++;memoryStore.putUInt("sesiones",sessions);if(screen==FOCUS)showFocus();}
    }
  }
  if(!(screen==MEMORY_BALL && ballRunning)) analogWrite(LED_PIN,0);
  delay(5);
}
