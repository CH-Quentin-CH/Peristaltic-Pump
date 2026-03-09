
#include <EEPROM.h>  // Mémoire arduino
#include <LiquidCrystal_I2C.h>
#include <string.h>
#include <Wire.h>
#include <AccelStepper.h>


// Définition des broches du moteur pas à pas

const byte stepX = 6;
const byte dirX = 5;


// Définition des broches de l'encodeur KY-040
const byte speaker = 2;    // Buzzer
const byte encodeurA = 7;  // CLK
const byte encodeurB = 3;  // DT

const byte encodeur2A = 8;  // CLK // deuxième encodeur rotatif
const byte encodeur2B = 9;  // DT

const byte bouton = 4;    // SW
const byte bouton2 = 10;  // SW deuxième encodeur

// Variables pour le contrôle de l'encodeur et du bouton

int etatPrecedentLigneCLK;
int etatPrecedentLigneDT;
int etatActuelDeLaLigneCLK;
int etatActuelDeLaLigneDT;

int etatPrecedentLigneCLK2;
int etatPrecedentLigneDT2;
int etatActuelDeLaLigneCLK2;
int etatActuelDeLaLigneDT2;


byte nouveauDiametre = 0;  // Sélection du diamètre du tuyau

byte mode = 0;

int debit = 0;

byte cyclic = 0;

double nouvelleposition = 0;

double positionX = 0;  // Réglage du débit

char Affichage[20];

char MUSIQUE[20];

byte cycle = 0;

byte periode = 0;

byte heure = 0;

int cran = 0;

double Kmoyenne;
int adresseKmoyenne = 0;

byte minute = 0;

byte musique;

int volume = 0;

byte Diametre = 0;


byte modePrecedent = -1;  // Force l'affichage au premier démarrage

unsigned long dernierPas = 0;

bool distance = true;


// Initialisation de l'afficheur LCD
AccelStepper Moteur(AccelStepper ::DRIVER, stepX, dirX);
LiquidCrystal_I2C lcd(0x20, 16, 2);



void changement_diametre_tuyau();
void afficherDebit();
void moteur();

void Mode();

void utilisation();
void dossage();
void cyclique();
void Nettoyage();
void Manuel();
void Temps();
void speak();
void Calibration();
void Parametre();
void message();
void song();

void playTone(int frequency, int duration) {
  long period = 1000000L / frequency;
  long cycles = (long)frequency * duration / 1000;
  for (long i = 0; i < cycles; i++) {
    digitalWrite(stepX, HIGH);
    delayMicroseconds(period / 2);
    digitalWrite(stepX, LOW);
    delayMicroseconds(period / 2);
  }
}


void setup() {

  Serial.begin(9600);  // Initialisation de la communication série


  lcd.init();
  lcd.backlight();

  // Configuration des broches
  pinMode(stepX, OUTPUT);
  pinMode(dirX, OUTPUT);
  pinMode(encodeurA, INPUT);
  pinMode(encodeurB, INPUT);
  pinMode(bouton, INPUT_PULLUP);  // Utilisation de la résistance pull-up interne
  pinMode(encodeur2A, INPUT);
  pinMode(encodeur2B, INPUT);
  pinMode(bouton2, INPUT_PULLUP);
  digitalWrite(dirX, HIGH);

  etatPrecedentLigneCLK = digitalRead(encodeurA);
  etatPrecedentLigneDT = digitalRead(encodeurB);

  etatPrecedentLigneCLK2 = digitalRead(encodeur2A);
  etatPrecedentLigneDT2 = digitalRead(encodeur2B);

  EEPROM.get(adresseKmoyenne, Kmoyenne);

  if (isnan(Kmoyenne) || Kmoyenne <= 0) {
    Kmoyenne = 1.0;
  }


  // Message de démarrage
  lcd.print(F("Bienvenue :-)"));
  lcd.setCursor(2, 1);
  lcd.print(F("Projet_GP4A"));
  delay(3000);
  lcd.clear();
  lcd.print(F("Pompe"));
  lcd.setCursor(1, 1);
  lcd.print(F("Peristaltique"));
  delay(2000);
  lcd.clear();
  lcd.print(F("Correction de"));
  lcd.setCursor(1, 1);
  lcd.print(F("K = "));
  lcd.setCursor(6, 1);
  lcd.print(Kmoyenne);
  delay(2000);

  message();
}

void loop() {



  if (mode != modePrecedent) {  // Fonction normale manuelle

    lcd.clear();
    modePrecedent = mode;  // On mémorise le nouveau mode
  }

  if (mode == 0) Mode();
  else if (mode == 1) utilisation();
  else if (mode == 2) dossage();
  else if (mode == 3) Temps();
  else if (mode == 4) Nettoyage();
  else if (mode == 5) Manuel();
  else if (mode == 6) speak();
  else if (mode == 7) Calibration();
  else if (mode == 8) Parametre();
}




void Mode() {

  mode = 1;
  positionX = 0;
  bool condition = true;

  lcd.clear();
  lcd.print("Mode :");

  while (condition) {


    // Lecture de l'encodeur pour ajuster le débit
    etatActuelDeLaLigneCLK = digitalRead(encodeurA);
    etatActuelDeLaLigneDT = digitalRead(encodeurB);

    if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
      if (etatActuelDeLaLigneCLK == LOW) {

        if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

          mode += 1;  // Rotation horaire → augmentation du débit

        } else {

          mode -= 1;  // Rotation antihoraire → diminution du débit
        }

        if (mode > 8) mode = 8;
        if (mode < 1) mode = 1;
        if (mode == 1) strcpy(Affichage, "General       ");
        if (mode == 2) strcpy(Affichage, "Dosages       ");
        if (mode == 3) strcpy(Affichage, "Cyclique      ");
        if (mode == 4) strcpy(Affichage, "Nettoyage     ");
        if (mode == 5) strcpy(Affichage, "Manuel        ");
        if (mode == 6) strcpy(Affichage, "Musique       ");
        if (mode == 7) strcpy(Affichage, "Calibration   ");
        if (mode == 8) strcpy(Affichage, "Parametre     ");
      }
      etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;
      etatPrecedentLigneDT = etatActuelDeLaLigneDT;
    }

    lcd.setCursor(1, 1);
    lcd.print(Affichage);


    if (digitalRead(bouton) == 0) {

      song();
      lcd.clear();
      condition = false;
    }
  }
}

void utilisation() {

  bool utilisation = true;

  lcd.print(F("Choisir diametre"));
  lcd.setCursor(0, 1);
  lcd.print("de tuyau 4.6.8...");


  while (utilisation) {

    // Lecture de l'encodeur pour ajuster le débit
    etatActuelDeLaLigneCLK = digitalRead(encodeurA);
    etatActuelDeLaLigneDT = digitalRead(encodeurB);


    if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
      if (etatActuelDeLaLigneCLK == LOW) {

        if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {


          cran += 1;  // Rotation horaire → augmentation du débit

        } else {

          cran -= 1;  // Rotation antihoraire → diminution du débit
        }
        if (cran < 0) cran = 0;
      }

      positionX = (double(cran) * nouvelleposition);  //  4 car nous sommes en 4 microsteps et non en full step
      afficherDebit();


      etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent encodeur 2
      etatPrecedentLigneDT = etatActuelDeLaLigneDT;
    }

    etatActuelDeLaLigneCLK2 = digitalRead(encodeur2A);
    etatActuelDeLaLigneDT2 = digitalRead(encodeur2B);

    if (etatActuelDeLaLigneCLK2 != etatPrecedentLigneCLK2) {
      if (etatActuelDeLaLigneCLK2 == LOW) {

        if (etatActuelDeLaLigneCLK2 != etatActuelDeLaLigneDT2) {


          cran += 10;  // Rotation horaire → augmentation du débit

        } else {

          cran -= 10;  // Rotation antihoraire → diminution du débit
        }
        if (cran < 0) cran = 0;
      }

      positionX = (double(cran) * nouvelleposition);

      afficherDebit();

      etatPrecedentLigneCLK2 = etatActuelDeLaLigneCLK2;  // Met à jour l'état précédent encodeur 2
      etatPrecedentLigneDT2 = etatActuelDeLaLigneDT2;
    }

    moteur();


    if (digitalRead(bouton) == 0) {

      long debut = millis();

      // Attente que le bouton soit relâché
      while (digitalRead(bouton) == 0) {
        positionX = 0;
      }

      long duree = millis() - debut;

      if (duree < 1000) {
        song();
        changement_diametre_tuyau();

      } else {

        nouveauDiametre = 0;
        positionX = 0;
        utilisation = false;
        mode = 0;
      }
    }
  }
}



void moteur() {


  if (positionX <= 0) return;

  float stepsPerSecond = (positionX * 800.0 / 60.0);  // positionX est en tr/min * 4 car nous somme en 4 microsteps

  if (stepsPerSecond < 0.1) return;

  unsigned long intervalle = 1000000UL / stepsPerSecond;
  -50;
  unsigned long tempsActuel = micros();

  if (tempsActuel - dernierPas >= intervalle) {

    dernierPas = tempsActuel;


    digitalWrite(stepX, HIGH);
    delayMicroseconds(40);
    digitalWrite(stepX, LOW);

    delayMicroseconds(intervalle);
  }
}


// Fonction pour afficher le diamètre du tuyau sélectionné
void changement_diametre_tuyau() {

  positionX = 0;
  nouvelleposition = 0;

  bool modeChangement = true;

  lcd.clear();
  lcd.print(F("Nouveau diametre"));
  lcd.setCursor(0, 1);
  lcd.print(F("Tuyau :"));




  while (modeChangement) {

    // Lecture de l'encodeur pour ajuster le débit
    etatActuelDeLaLigneCLK = digitalRead(encodeurA);
    etatActuelDeLaLigneDT = digitalRead(encodeurB);

    if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
      if (etatActuelDeLaLigneCLK == LOW) {

        if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

          nouveauDiametre += 1;  // Rotation horaire → augmentation du débit

        } else {

          nouveauDiametre -= 1;  // Rotation antihoraire → diminution du débit
        }
        if (nouveauDiametre < 1) nouveauDiametre = 1;
      }



      etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent
      etatPrecedentLigneDT = etatActuelDeLaLigneDT;
    }

    lcd.setCursor(8, 1);
    lcd.print(nouveauDiametre);
    lcd.setCursor(11, 1);
    lcd.print(F("mm  "));


    if (digitalRead(bouton) == 0) {

      song();

      modeChangement = false;

      nouvelleposition = 2000.0 * (double)(Kmoyenne) / (M_PI * M_PI * (double)(nouveauDiametre) * (double)(nouveauDiametre)*30.0);


      afficherDebit();
      moteur();
    }
  }
}




// Fonction pour afficher le débit volumique en fonction du diamètre sélectionné


void afficherDebit() {

  lcd.clear();
  lcd.print(F("Debit_volumique:    "));


  // Calcul du débit en fonction du diamètre et de la position de l'encodeur
  debit = 0;

  debit = (positionX * (M_PI * 30) * ((M_PI) * (nouveauDiametre) * (nouveauDiametre)) / 2000);



  if (debit > 200) debit = 200;

  if (debit == 0) {

    lcd.setCursor(0, 0);
    lcd.print(F("Debit = 0 ml/min"));
    lcd.setCursor(0, 1);
    lcd.print(F("Diametre:       "));
    lcd.setCursor(10, 1);
    lcd.print(nouveauDiametre);
    lcd.setCursor(13, 1);
    lcd.print(F("mm    "));
  } else {
    lcd.setCursor(1, 1);
    lcd.print(debit);
    lcd.setCursor(6, 1);
    lcd.print(F("mL/min    "));
  }
}



void dossage() {

  bool dossage = true;
  byte Diametre = 0;
  int volume = 0;


  lcd.print(F("Quel volume ?"));



  while (dossage) {

    etatActuelDeLaLigneCLK = digitalRead(encodeurA);
    etatActuelDeLaLigneDT = digitalRead(encodeurB);

    if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
      if (etatActuelDeLaLigneCLK == LOW) {

        if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

          volume += 1;  // Rotation horaire → augmentation du débit

        } else {

          volume -= 1;  // Rotation antihoraire → diminution du débit
        }
        if (volume < 0) volume = 0;
      }


      etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent encodeur 1
      etatPrecedentLigneDT = etatActuelDeLaLigneDT;
    }


    etatActuelDeLaLigneCLK2 = digitalRead(encodeur2A);
    etatActuelDeLaLigneDT2 = digitalRead(encodeur2B);

    if (etatActuelDeLaLigneCLK2 != etatPrecedentLigneCLK2) {
      if (etatActuelDeLaLigneCLK2 == LOW) {

        if (etatActuelDeLaLigneCLK2 != etatActuelDeLaLigneDT2) {


          volume += 10;  // Rotation horaire → augmentation du débit

        } else {

          volume -= 10;  // Rotation antihoraire → diminution du débit
        }
        if (volume < 0) volume = 0;
      }

      etatPrecedentLigneCLK2 = etatActuelDeLaLigneCLK2;  // Met à jour l'état précédent encodeur 2
      etatPrecedentLigneDT2 = etatActuelDeLaLigneDT2;
    }


    lcd.setCursor(2, 1);
    lcd.print(volume);
    lcd.setCursor(6, 1);
    lcd.print(F("ml    "));



    if (digitalRead(bouton) == 0) {

      long debut = millis();

      // Attente que le bouton soit relâché
      while (digitalRead(bouton) == 0) {
      }

      long duree = millis() - debut;

      if (duree < 1000) {

        song();  // pour éviter que les deux if digitalRead(bouton) s'enchaine directement donc on n'attend un peu
        dossage = false;
        lcd.clear();

      } else {

        delay(500);  // pour éviter que les deux if digitalRead(bouton) s'enchaine directement donc on n'attend un peu
        dossage = false;
        lcd.clear();
        mode = 0;
      }
    }

    bool boucle = true;
    lcd.print(F("Tuyau Diametre :"));

    while (boucle) {


      etatActuelDeLaLigneCLK = digitalRead(encodeurA);
      etatActuelDeLaLigneDT = digitalRead(encodeurB);

      if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
        if (etatActuelDeLaLigneCLK == LOW) {

          if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

            Diametre += 1;  // Rotation horaire → augmentation du débit

          } else {

            Diametre -= 1;  // Rotation antihoraire → diminution du débit
          }
          if (Diametre < 1) Diametre = 1;
        }

        etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent
        etatPrecedentLigneDT = etatActuelDeLaLigneDT;
      }


      lcd.setCursor(1, 1);
      lcd.print(Diametre, 1);
      lcd.setCursor(6, 1);
      lcd.print(F("mm"));


      if (digitalRead(bouton) == 0) {

        song();
        lcd.clear();
        boucle = false;
      }
    }


    bool transport = true;

    lcd.print(F("Transport de"));
    lcd.setCursor(1, 1);
    lcd.print(volume);
    lcd.setCursor(6, 1);
    lcd.print(F("ml"));

    while (transport) {


      if (cyclic == 0) {

        unsigned long tempsFonctionnement = 0;

        if (Diametre == 4) {

          if (volume <= 50) tempsFonctionnement = 1.80126 * (double)volume / Kmoyenne * double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/16 tr/s avec t = v * 1000 /pi^2*D^2 *R* 30 * n en tour/s

          if (volume > 50) tempsFonctionnement = 0.90063 * (double)volume / Kmoyenne * double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/8 tr/s avec t = v * 1000 /pi^2*D^2 *R* 30 * n en tour/s

        }

        else if (Diametre == 6) {


          if (volume > 50) tempsFonctionnement = 0.90063 * (double)volume / Kmoyenne * double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/8 tr/s avec t = v * 1000 /pi^2*D^2 *R* 30 * n en tour/s

        }

        else if (Diametre == 8) {

          if (volume <= 50) tempsFonctionnement = 3.60253 * (double)volume / Kmoyenne * double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/32 tr/s avec t = v * 1000 /pi^2*D^2 *R* 30 * n en tour/s

          if (volume > 50) tempsFonctionnement = 0.90063 * (double)volume / Kmoyenne * double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/8 tr/s avec t = v * 1000 /pi^2*D^2 *R* 30 * n en tour/s
        }

        else {

          tempsFonctionnement = 0.90063 * (double)volume / Kmoyenne * double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/8 tr/s avec t = v * 1000 /pi^2*D^2 *R* 30 * n en tour/s
        }

        unsigned long debut = millis();


        while (millis() - debut < tempsFonctionnement) {

          positionX = 60 / 8;
          moteur();

          if (digitalRead(bouton) == 0) {

            song();
            transport = false;
            mode = 0;
          }
        }

        tone(2, 440);
        delay(1000);
        tone(2, 440);
        delay(1000);
        tone(2, 440);
        delay(1000);

        transport = false;
        mode = 0;

      }

      else if (cyclic == 1) {  // si mode cyclique actif

        lcd.clear();
        lcd.print("Mode cyclique");
        lcd.setCursor(0, 1);
        lcd.print("actif");
        lcd.setCursor(6, 1);
        lcd.print("V =");
        lcd.setCursor(10, 1);
        lcd.print(volume);
        lcd.setCursor(13, 1);
        lcd.print("mm");

        byte compteur = 0;

        unsigned long tempsFonctionnement = 0;

        if (Diametre == 4) {

          if (volume <= 50) tempsFonctionnement = 1.80126 * (double)volume / Kmoyenne * double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/16 tr/s avec t = v * 1000 /pi^2*D^2 *R* 30 * n en tour/s

          if (volume > 50) tempsFonctionnement = 0.90063 * (double)volume / Kmoyenne * double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/8 tr/s avec t = v * 1000 /pi^2*D^2 *R* 30 * n en tour/s

        }

        else if (Diametre == 6) {


          if (volume > 50) tempsFonctionnement = 0.90063 * (double)volume / Kmoyenne * double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/8 tr/s avec t = v * 1000 /pi^2*D^2 *R* 30 * n en tour/s

        }

        else if (Diametre == 8) {

          if (volume <= 50) tempsFonctionnement = 3.60253 * (double)volume / Kmoyenne * double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/32 tr/s avec t = v * 1000 /pi^2*D^2 *R* 30 * n en tour/s

          if (volume > 50) tempsFonctionnement = 0.90063 * (double)volume / Kmoyenne * double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/8 tr/s avec t = v * 1000 /pi^2*D^2 *R* 30 * n en tour/s
        }

        else {

          tempsFonctionnement = 0.90063 * (double)volume / Kmoyenne * double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/8 tr/s avec t = v * 1000 /pi^2*D^2 *R* 30 * n en tour/s
        }

        unsigned long dureeCycle = (heure * 3600000 + minute * 60000) / periode;

        unsigned long debutProgramme = millis();

        while (transport) {

          while (compteur < periode) {

            unsigned long maintenant = millis();


            // Vérifie si le temps du cycle est écoulé
            if (maintenant - debutProgramme >= dureeCycle) {

              debutProgramme = maintenant;

              // Démarre le moteur pendant le temps de fonctionnement
              while (millis() - debutProgramme < tempsFonctionnement) {

                positionX = 60 / 8;
                moteur();
              }

              compteur++;
              debutProgramme = millis();  // Préparer pour le prochain cycle
            }

            if (compteur >= periode) {


              tone(2, 440);
              delay(1000);
              tone(2, 440);
              delay(1000);
              tone(2, 440);
              delay(1000);

              lcd.clear();
              transport = false;
              cyclic = 0;
              mode = 0;
            }

            if (digitalRead(bouton) == 0) {

              lcd.clear();
              song();
              compteur = periode;
              transport = false;
              cyclic = 0;
              mode = 0;
            }
          }
        }
      }
    }
  }
}


void Temps() {

  minute = 0;
  heure = 0;

  bool temps = true;

  lcd.print(F("Duree du cycle :"));


  while (temps) {

    etatActuelDeLaLigneCLK = digitalRead(encodeurA);
    etatActuelDeLaLigneDT = digitalRead(encodeurB);

    if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
      if (etatActuelDeLaLigneCLK == LOW) {

        if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

          heure += 1;  // Rotation horaire → augmentation du débit

        } else {

          heure -= 1;  // Rotation antihoraire → diminution du débit
        }
        if (heure < 0) heure = 0;
      }

      Serial.print('h');
      Serial.println(heure);
      lcd.setCursor(0, 1);
      lcd.print(heure);
      lcd.setCursor(2, 1);
      lcd.print(F(" h "));
      lcd.setCursor(6, 1);
      lcd.print(minute);
      lcd.setCursor(8, 1);
      lcd.print(F(" m    "));

      etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent
      etatPrecedentLigneDT = etatActuelDeLaLigneDT;
    }



    if (digitalRead(bouton) == 0) {

      song();
      temps = false;
    }
  }


  bool minutes = true;

  while (minutes) {

    etatActuelDeLaLigneCLK = digitalRead(encodeurA);
    etatActuelDeLaLigneDT = digitalRead(encodeurB);

    if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
      if (etatActuelDeLaLigneCLK == LOW) {

        if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

          minute += 1;  // Rotation horaire → augmentation du débit

        } else {

          minute -= 1;  // Rotation antihoraire → diminution du débit
        }
        if (minute < 0) minute = 0;

        if (minute > 60) {
          heure++;
          minute = 0;
        }
      }

      lcd.setCursor(0, 1);
      lcd.print(heure);
      lcd.setCursor(2, 1);
      lcd.print(F(" h "));
      lcd.setCursor(6, 1);
      lcd.print(minute);
      lcd.setCursor(8, 1);
      lcd.print(F(" m    "));

      etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent
      etatPrecedentLigneDT = etatActuelDeLaLigneDT;
    }

    if (digitalRead(bouton) == 0) {

      song();
      lcd.clear();
      minutes = false;
      cyclique();
    }
  }
}


void cyclique() {

  periode = 1;
  bool reglage = true;

  lcd.print(F("Combien de Cycle ?"));
  lcd.setCursor(0, 1);
  lcd.print(F("Cycle ="));

  while (reglage) {


    etatActuelDeLaLigneCLK = digitalRead(encodeurA);
    etatActuelDeLaLigneDT = digitalRead(encodeurB);

    if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
      if (etatActuelDeLaLigneCLK == LOW) {

        if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

          periode += 1;  // Rotation horaire → augmentation du débit

        } else {

          periode -= 1;  // Rotation antihoraire → diminution du débit
        }
        if (periode < 1) periode = 1;
      }

      lcd.setCursor(8, 1);
      lcd.print(periode);
      lcd.print("    ");

      etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent
      etatPrecedentLigneDT = etatActuelDeLaLigneDT;
    }

    etatActuelDeLaLigneCLK2 = digitalRead(encodeur2A);
    etatActuelDeLaLigneDT2 = digitalRead(encodeur2B);

    if (etatActuelDeLaLigneCLK2 != etatPrecedentLigneCLK2) {
      if (etatActuelDeLaLigneCLK2 == LOW) {

        if (etatActuelDeLaLigneCLK2 != etatActuelDeLaLigneDT2) {


          periode += 10;  // Rotation horaire → augmentation du débit

        } else {

          periode -= 10;  // Rotation antihoraire → diminution du débit
        }
        if (periode < 1) periode = 1;
      }

      lcd.setCursor(8, 1);
      lcd.print(periode);
      lcd.print("    ");


      etatPrecedentLigneCLK2 = etatActuelDeLaLigneCLK2;  // Met à jour l'état précédent
      etatPrecedentLigneDT2 = etatActuelDeLaLigneDT2;
    }


    if (digitalRead(bouton) == 0) {

      long debut = millis();

      // Attente que le bouton soit relâché
      while (digitalRead(bouton) == 0) {
      }

      long duree = millis() - debut;

      if (duree < 1000) {

        song();
        reglage = false;
        cyclic++;
        mode = 2;

      } else {

        delay(500);
        reglage = false;
        cyclic = 0;
        mode = 0;
      }
    }
  }
}

void Nettoyage() {

  bool boucle = true;

  lcd.print(F("Purge du circuit"));
  lcd.setCursor(0, 1);
  lcd.print(F("En cours..."));


  while (boucle) {

    positionX = 120;
    moteur();

    if (digitalRead(bouton) == 0) {

      song();
      boucle = false;
      mode = 0;
    }
  }
}



void Manuel() {

  int positionPas = 0;
  bool manuel1 = true;

  Moteur.setMaxSpeed(200);
  Moteur.setAcceleration(150);
  positionPas = Moteur.currentPosition();

  lcd.clear();
  lcd.print(F("Mode manuel"));
  lcd.setCursor(0, 1);
  lcd.print(F("En cours..."));


  while (manuel1) {

    etatActuelDeLaLigneCLK = digitalRead(encodeurA);
    etatActuelDeLaLigneDT = digitalRead(encodeurB);

    if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
      if (etatActuelDeLaLigneCLK == LOW) {

        if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

          positionPas += 10;  // Rotation horaire → augmentation du débit

        } else {

          positionPas -= 10;  // Rotation antihoraire → diminution du débit
        }
      }
      etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent
      etatPrecedentLigneDT = etatActuelDeLaLigneDT;
    }



    Moteur.moveTo(positionPas);
    Moteur.run();


    if (digitalRead(bouton) == 0) {

      song();
      positionPas = Moteur.currentPosition();
      manuel1 = false;
      mode = 0;
    }
  }
}




void speak() {

  bool speak = true;

  lcd.print(F("Quelle musique ?"));

  while (speak) {

    etatActuelDeLaLigneCLK = digitalRead(encodeurA);
    etatActuelDeLaLigneDT = digitalRead(encodeurB);

    if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
      if (etatActuelDeLaLigneCLK == LOW) {

        if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

          musique += 1;  // Rotation horaire → augmentation du débit

        } else {

          musique -= 1;  // Rotation antihoraire → diminution du débit
        }
        if (musique < 1) musique = 3;
        if (musique > 3) musique = 1;
        if (musique == 1) strcpy(MUSIQUE, "Starwars_");
        if (musique == 2) strcpy(MUSIQUE, "MarioBros");
        if (musique == 3) strcpy(MUSIQUE, " Tetris  ");
      }


      etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent
      etatPrecedentLigneDT = etatActuelDeLaLigneDT;
    }



    if (musique == 0) {

      lcd.setCursor(2, 1);
      lcd.print(F("Attente"));
    }

    lcd.setCursor(2, 1);
    lcd.print(MUSIQUE);

    if (digitalRead(bouton) == 0) {

      long debut = millis();

      // Attente que le bouton soit relâché
      while (digitalRead(bouton) == 0) {
      }

      long duree = millis() - debut;

      if (duree < 1000) {

        speak = false;

      } else {

        speak = false;
        musique = 0;
        mode = 0;
      }
    }
  }


  if (musique == 1) {

    lcd.clear();
    lcd.print(F("Who speak ?"));
    lcd.setCursor(2, 1);
    lcd.print(F("R2D2 its you ?"));

    // Intro Star Wars
    playTone(440, 500);  // A4
    delay(100);
    playTone(440, 500);  // A4
    delay(100);
    playTone(440, 500);  // A4
    delay(100);
    playTone(349, 350);  // F4
    delay(100);
    playTone(523, 150);  // C5
    delay(100);
    playTone(440, 500);  // A4
    delay(100);
    playTone(349, 350);  // F4
    delay(100);
    playTone(523, 150);  // C5
    delay(100);
    playTone(440, 1000);  // A4
    delay(100);
    playTone(659, 500);  // E5
    delay(100);
    playTone(659, 500);  // E5
    delay(100);
    playTone(659, 500);  // E5
    delay(100);
    playTone(698, 350);  // F5
    delay(100);
    playTone(523, 150);  // C5
    delay(100);
    playTone(415, 500);  // G#4
    delay(100);
    playTone(349, 350);  // F4
    delay(100);
    playTone(523, 150);  // C5
    delay(100);
    playTone(440, 1000);  // A4
    delay(1000);


    musique = 0;
    mode = 0;
  }

  if (musique == 2) {

    lcd.clear();
    lcd.print(F("MarioBros :-)"));

    playTone(660, 100);  // E5
    delay(150);
    playTone(660, 100);  // E5
    delay(200);
    playTone(660, 100);  // E5
    delay(200);
    playTone(510, 100);  // C5
    delay(100);
    playTone(660, 100);  // E5
    delay(200);
    playTone(770, 100);  // G5
    delay(350);
    playTone(380, 100);  // G4
    delay(375);
    playTone(510, 100);  // C5
    delay(250);
    playTone(380, 100);  // G4
    delay(200);
    playTone(320, 100);  // E4
    delay(300);
    playTone(440, 100);  // A4
    delay(200);
    playTone(480, 80);  // A#4
    delay(230);
    playTone(450, 100);  // A4
    delay(150);
    playTone(430, 100);  // G#4
    delay(200);
    playTone(380, 100);  // G4
    delay(200);
    playTone(660, 100);  // E5
    delay(200);
    playTone(760, 100);  // G5
    delay(200);
    playTone(860, 100);  // A5
    delay(200);
    playTone(700, 100);  // F5
    delay(150);
    playTone(760, 100);  // G5
    delay(250);
    playTone(660, 100);  // E5
    delay(100);
    playTone(520, 100);  // C5
    delay(100);
    playTone(580, 100);  // D5
    delay(100);
    playTone(480, 100);  // B4
    delay(100);


    musique = 0;
    mode = 0;
  }


  if (musique == 3) {

    lcd.clear();
    lcd.print(F("Tetris baby :-)"));


    playTone(659, 125);
    delay(125);  // E5
    playTone(494, 125);
    delay(125);  // B4
    playTone(523, 125);
    delay(125);  // C5
    playTone(587, 125);
    delay(125);  // D5
    playTone(523, 125);
    delay(125);  // C5
    playTone(494, 125);
    delay(125);  // B4
    playTone(440, 125);
    delay(125);  // A4
    playTone(440, 125);
    delay(125);  // A4

    // Phrase 2
    playTone(523, 125);
    delay(125);  // C5
    playTone(659, 125);
    delay(125);  // E5
    playTone(587, 125);
    delay(125);  // D5
    playTone(523, 125);
    delay(125);  // C5
    playTone(494, 125);
    delay(125);  // B4
    playTone(523, 125);
    delay(125);  // C5

    // Phrase 3
    playTone(440, 125);
    delay(125);  // A4
    playTone(440, 125);
    delay(125);  // A4
    playTone(523, 125);
    delay(125);  // C5
    playTone(494, 125);
    delay(125);  // B4
    playTone(440, 125);
    delay(125);  // A4
    playTone(392, 125);
    delay(125);  // G4
    playTone(392, 125);
    delay(125);  // G4

    // Phrase 4
    playTone(440, 125);
    delay(125);  // A4
    playTone(494, 125);
    delay(125);  // B4
    playTone(523, 125);
    delay(125);  // C5
    playTone(440, 125);
    delay(125);  // A4
    playTone(440, 125);
    delay(125);  // A4
    playTone(440, 125);
    delay(125);  // A4


    musique = 0;
    mode = 0;
  }
}

void Calibration() {

  bool dossage = true;
  bool dossage2 = true;
  bool manuel = true;
  bool automatique = true;

  double k = 0;
  double Kmoyenne = 0;
  byte MODE = 0;
  byte Diametre = 0;
  int volume = 0;
  double nombreToursSeconde = 0;

  unsigned long tempsExperimental = 0;
  unsigned long tempsFonctionnement = 0;
  unsigned long deltat = 0;

  lcd.print(F("MA ou AU ?"));
  lcd.setCursor(0, 1);

  while (dossage2) {


    etatActuelDeLaLigneCLK = digitalRead(encodeurA);
    etatActuelDeLaLigneDT = digitalRead(encodeurB);

    if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
      if (etatActuelDeLaLigneCLK == LOW) {

        if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

          MODE += 1;  // Rotation horaire → augmentation du débit

        } else {

          MODE -= 1;  // Rotation antihoraire → diminution du débit
        }
        if (MODE < 0) MODE = 0;
        if (MODE > 1) MODE = 1;
      }


      etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent encodeur 1
      etatPrecedentLigneDT = etatActuelDeLaLigneDT;
    }

    if (MODE == 0) {
      lcd.print("Calibration MA");
    }

    if (MODE == 1) {
      lcd.print("Calibration AU");
    }


    if (digitalRead(bouton) == 0) {

      long debut = millis();

      // Attente que le bouton soit relâché
      while (digitalRead(bouton) == 0) {
      }

      long duree = millis() - debut;

      if (duree < 1000) {

        delay(500);  // pour éviter que les deux if digitalRead(bouton) s'enchaine directement donc on n'attend un peu
        dossage2 = false;
        lcd.clear();

      } else {

        delay(500);  // pour éviter que les deux if digitalRead(bouton) s'enchaine directement donc on n'attend un peu
        dossage2 = false;
        lcd.clear();
        mode = 0;
      }
    }
  }


  if (MODE == 0) {


    lcd.print(F("Quel volume ?"));

    while (dossage) {

      etatActuelDeLaLigneCLK = digitalRead(encodeurA);
      etatActuelDeLaLigneDT = digitalRead(encodeurB);

      if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
        if (etatActuelDeLaLigneCLK == LOW) {

          if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

            volume += 1;  // Rotation horaire → augmentation du débit

          } else {

            volume -= 1;  // Rotation antihoraire → diminution du débit
          }
          if (volume < 0) volume = 0;
        }


        etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent encodeur 1
        etatPrecedentLigneDT = etatActuelDeLaLigneDT;
      }


      etatActuelDeLaLigneCLK2 = digitalRead(encodeur2A);
      etatActuelDeLaLigneDT2 = digitalRead(encodeur2B);

      if (etatActuelDeLaLigneCLK2 != etatPrecedentLigneCLK2) {
        if (etatActuelDeLaLigneCLK2 == LOW) {

          if (etatActuelDeLaLigneCLK2 != etatActuelDeLaLigneDT2) {


            volume += 10;  // Rotation horaire → augmentation du débit

          } else {

            volume -= 10;  // Rotation antihoraire → diminution du débit
          }
          if (volume < 0) volume = 0;
        }


        etatPrecedentLigneCLK2 = etatActuelDeLaLigneCLK2;  // Met à jour l'état précédent encodeur 2
        etatPrecedentLigneDT2 = etatActuelDeLaLigneDT2;
      }


      lcd.setCursor(2, 1);
      lcd.print(volume);
      lcd.setCursor(5, 1);
      lcd.print(F("ml    "));



      if (digitalRead(bouton) == 0) {

        song();  // pour éviter que les deux if digitalRead(bouton) s'enchaine directement donc on n'attend un peu
        dossage = false;
        lcd.clear();
      }
    }


    bool boucle = true;
    lcd.print(F("Tuyau Diametre :"));

    while (boucle) {


      etatActuelDeLaLigneCLK = digitalRead(encodeurA);
      etatActuelDeLaLigneDT = digitalRead(encodeurB);

      if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
        if (etatActuelDeLaLigneCLK == LOW) {

          if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

            Diametre += 1;  // Rotation horaire → augmentation du débit

          } else {

            Diametre -= 1;  // Rotation antihoraire → diminution du débit
          }
          if (Diametre < 1) Diametre = 1;
        }

        etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent
        etatPrecedentLigneDT = etatActuelDeLaLigneDT;
      }


      lcd.setCursor(1, 1);
      lcd.print(Diametre);
      lcd.setCursor(6, 1);
      lcd.print(F("mm"));


      if (digitalRead(bouton) == 0) {

        song();
        lcd.clear();
        boucle = false;
      }
    }



    lcd.print(F("Fonctionnement"));
    lcd.setCursor(0, 1);
    lcd.print(F("en cours..."));

    for (byte i = 0; i < 2; i++) {

      bool boucle2 = true;
      int volumeExp = 0;

      lcd.print(F("Entrez le volume"));
      lcd.setCursor(0, 1);
      lcd.print(F("obtenu v ="));


      while (boucle2) {


        etatActuelDeLaLigneCLK = digitalRead(encodeurA);
        etatActuelDeLaLigneDT = digitalRead(encodeurB);

        if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
          if (etatActuelDeLaLigneCLK == LOW) {

            if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

              volumeExp += 1;  // Rotation horaire → augmentation du débit

            } else {

              volumeExp -= 1;  // Rotation antihoraire → diminution du débit
            }
            if (volumeExp < 0) volumeExp = 0;
          }

          etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent encodeur 1
          etatPrecedentLigneDT = etatActuelDeLaLigneDT;
        }


        etatActuelDeLaLigneCLK2 = digitalRead(encodeur2A);
        etatActuelDeLaLigneDT2 = digitalRead(encodeur2B);

        if (etatActuelDeLaLigneCLK2 != etatPrecedentLigneCLK2) {
          if (etatActuelDeLaLigneCLK2 == LOW) {

            if (etatActuelDeLaLigneCLK2 != etatActuelDeLaLigneDT2) {


              volumeExp += 10;  // Rotation horaire → augmentation du débit

            } else {

              volumeExp -= 10;  // Rotation antihoraire → diminution du débit
            }
            if (volumeExp < 0) volumeExp = 0;
          }

          etatPrecedentLigneCLK2 = etatActuelDeLaLigneCLK2;  // Met à jour l'état précédent encodeur 2
          etatPrecedentLigneDT2 = etatActuelDeLaLigneDT2;
        }


        lcd.setCursor(11, 1);
        lcd.print(volumeExp);
        lcd.setCursor(14, 1);
        lcd.print(F("ml    "));


        if (digitalRead(bouton) == 0) {

          song();  // pour éviter que les deux if digitalRead(bouton) s'enchaine directement donc on n'attend un peu
          lcd.clear();
          boucle2 = false;
        }
      }

      bool confirmation = true;

      deltat = (volume - volumeExp) / volume;

      k += (1.0 - (deltat));  // facteur de correction pour le débit réel et le volume réel
    }
  }



  if (MODE == 1) {

    lcd.print(F("Quel volume ?"));

    while (dossage) {

      etatActuelDeLaLigneCLK = digitalRead(encodeurA);
      etatActuelDeLaLigneDT = digitalRead(encodeurB);

      if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
        if (etatActuelDeLaLigneCLK == LOW) {

          if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

            volume += 1;  // Rotation horaire → augmentation du débit

          } else {

            volume -= 1;  // Rotation antihoraire → diminution du débit
          }
          if (volume < 0) volume = 0;
        }

        etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent encodeur 1
        etatPrecedentLigneDT = etatActuelDeLaLigneDT;
      }


      etatActuelDeLaLigneCLK2 = digitalRead(encodeur2A);
      etatActuelDeLaLigneDT2 = digitalRead(encodeur2B);

      if (etatActuelDeLaLigneCLK2 != etatPrecedentLigneCLK2) {
        if (etatActuelDeLaLigneCLK2 == LOW) {

          if (etatActuelDeLaLigneCLK2 != etatActuelDeLaLigneDT2) {


            volume += 10;  // Rotation horaire → augmentation du débit

          } else {

            volume -= 10;  // Rotation antihoraire → diminution du débit
          }
          if (volume < 0) volume = 0;
        }



        etatPrecedentLigneCLK2 = etatActuelDeLaLigneCLK2;  // Met à jour l'état précédent encodeur 2
        etatPrecedentLigneDT2 = etatActuelDeLaLigneDT2;
      }


      lcd.setCursor(2, 1);
      lcd.print(volume);
      lcd.setCursor(5, 1);
      lcd.print(F("ml    "));



      if (digitalRead(bouton) == 0) {

        song();  // pour éviter que les deux if digitalRead(bouton) s'enchaine directement donc on n'attend un peu
        dossage = false;
        lcd.clear();
      }
    }

    bool boucle = true;
    lcd.print(F("Tuyau Diametre :"));

    while (boucle) {


      etatActuelDeLaLigneCLK = digitalRead(encodeurA);
      etatActuelDeLaLigneDT = digitalRead(encodeurB);

      if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
        if (etatActuelDeLaLigneCLK == LOW) {

          if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

            Diametre += 1;  // Rotation horaire → augmentation du débit

          } else {

            Diametre -= 1;  // Rotation antihoraire → diminution du débit
          }
          if (Diametre < 1) Diametre = 1;
        }


        etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent
        etatPrecedentLigneDT = etatActuelDeLaLigneDT;
      }


      lcd.setCursor(1, 1);
      lcd.print(Diametre);
      lcd.setCursor(6, 1);
      lcd.print(F("mm"));


      if (digitalRead(bouton) == 0) {

        song();
        lcd.clear();
        boucle = false;
      }
    }



    lcd.print(F("Fonctionnement"));
    lcd.setCursor(0, 1);
    lcd.print(F("en cours..."));

    for (byte i = 0; i < 4; i++) {

      bool boucle1 = true;

      while (boucle1) {


        unsigned long tempsFonctionnement = 0;


        tempsFonctionnement = 0.900 * (double)volume / double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/8 tr/s avec t = v/pi^2*D^2 *R* 30 * n en tour/s


        unsigned long debut = millis();


        while (millis() - debut < tempsFonctionnement) {

          positionX = 60 / 8;
          moteur();

          if (digitalRead(bouton) == 0) {

            song();
            boucle1 = false;
            mode = 0;
          }
        }
        boucle1 = false;
        lcd.clear();
      }



      bool boucle2 = true;
      int volumeExp = 0;

      lcd.print(F("Entrez le volume"));
      lcd.setCursor(0, 1);
      lcd.print(F("obtenu v ="));


      while (boucle2) {



        etatActuelDeLaLigneCLK = digitalRead(encodeurA);
        etatActuelDeLaLigneDT = digitalRead(encodeurB);

        if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
          if (etatActuelDeLaLigneCLK == LOW) {

            if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

              volumeExp += 1;  // Rotation horaire → augmentation du débit

            } else {

              volumeExp -= 1;  // Rotation antihoraire → diminution du débit
            }
            if (volumeExp < 0) volumeExp = 0;
          }


          etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent encodeur 1
          etatPrecedentLigneDT = etatActuelDeLaLigneDT;
        }


        etatActuelDeLaLigneCLK2 = digitalRead(encodeur2A);
        etatActuelDeLaLigneDT2 = digitalRead(encodeur2B);

        if (etatActuelDeLaLigneCLK2 != etatPrecedentLigneCLK2) {
          if (etatActuelDeLaLigneCLK2 == LOW) {

            if (etatActuelDeLaLigneCLK2 != etatActuelDeLaLigneDT2) {


              volumeExp += 10;  // Rotation horaire → augmentation du débit

            } else {

              volumeExp -= 10;  // Rotation antihoraire → diminution du débit
            }
            if (volumeExp < 0) volumeExp = 0;
          }


          etatPrecedentLigneCLK2 = etatActuelDeLaLigneCLK2;  // Met à jour l'état précédent encodeur 2
          etatPrecedentLigneDT2 = etatActuelDeLaLigneDT2;
        }


        lcd.setCursor(11, 1);
        lcd.print(volumeExp);
        lcd.setCursor(14, 1);
        lcd.print(F("ml    "));


        if (digitalRead(bouton) == 0) {

          song();  // pour éviter que les deux if digitalRead(bouton) s'enchaine directement donc on n'attend un peu
          lcd.clear();
          boucle2 = false;
        }
      }

      bool confirmation = true;

      tempsFonctionnement = 0.900 * double(volume) / double((Diametre)) * double((Diametre));  // formule théorique pour n = 1/8 tr/s avec t = v/pi^2*D^2 *R* 30 * n en tour/s //  tempsFonctionnement = temps théorique
      tempsExperimental = 0.900 * double(volumeExp) / double((Diametre)) * double((Diametre));

      deltat = (tempsFonctionnement - tempsExperimental) / tempsFonctionnement;

      k += (1.0 - (deltat));  // facteur de correction pour le débit réel et le volume réel


      lcd.print(F("Confirmer"));
      lcd.setCursor(0, 1);
      lcd.print(F("prochain cycle      "));


      while (confirmation) {

        if (digitalRead(bouton) == 0) {

          lcd.clear();
          lcd.print(F("Fonctionnement"));
          lcd.setCursor(0, 1);
          lcd.print(F("en cours..."));

          delay(900);
          confirmation = false;
        }

        if (i == 4) {

          confirmation = false;
          boucle2 = false;
          boucle1 = false;
        }
      }
    }
  }

  Kmoyenne = k / 4.0;


  lcd.clear();
  lcd.print(F("Calibration"));
  lcd.setCursor(0, 1);
  lcd.print(F("finie"));
  lcd.setCursor(7, 1);
  lcd.print(F("k ="));
  lcd.setCursor(12, 1);
  lcd.print(Kmoyenne);

  delay(4000);

  EEPROM.put(Kmoyenne, Kmoyenne);

  mode = 0;
}

void Parametre() {

  bool parametre = true;
  byte titre = 0;

  lcd.clear();
  lcd.print(F("Caracteristiques "));

  while (parametre) {


    etatActuelDeLaLigneCLK = digitalRead(encodeurA);
    etatActuelDeLaLigneDT = digitalRead(encodeurB);

    if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
      if (etatActuelDeLaLigneCLK == LOW) {

        if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

          titre += 1;  // Rotation horaire → augmentation du débit

        } else {

          titre -= 1;  // Rotation antihoraire → diminution du débit
        }

        if (titre > 1) titre = 1;
        if (titre < 1) titre = 1;
        if (titre == 1) strcpy(Affichage, "Facteur Cr :      ");
      }
      etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // VOIR SI CA MARCHE ICI
      etatPrecedentLigneDT = etatActuelDeLaLigneDT;

      lcd.setCursor(0, 1);
      lcd.print(Affichage);
    }


    if (titre == 1) {

      lcd.setCursor(0, 1);
      lcd.print(F("k = "));
      lcd.setCursor(4, 1);
      lcd.print(Kmoyenne);
      lcd.setCursor(8, 1);
      lcd.print(F("       "));
    }

    if (digitalRead(bouton) == 0) {

      song();
      lcd.clear();
      parametre = false;
      mode = 0;
    }
  }
}

void message() {


  bool boucle = true;
  byte texte = 0;

  lcd.clear();
  lcd.print(F("Voulez vous "));
  lcd.setCursor(0, 1);
  lcd.print(F("calibrer ?"));
  lcd.setCursor(12, 1);

  while (boucle) {


    etatActuelDeLaLigneCLK = digitalRead(encodeurA);
    etatActuelDeLaLigneDT = digitalRead(encodeurB);

    if (etatActuelDeLaLigneCLK != etatPrecedentLigneCLK) {
      if (etatActuelDeLaLigneCLK == LOW) {

        if (etatActuelDeLaLigneCLK != etatActuelDeLaLigneDT) {

          texte += 1;  // Rotation horaire → augmentation du débit

        } else {

          texte -= 1;  // Rotation antihoraire → diminution du débit
        }
        if (texte < 0) texte = 0;
        if (texte > 1) texte = 1;
      }

      etatPrecedentLigneCLK = etatActuelDeLaLigneCLK;  // Met à jour l'état précédent encodeur 1
      etatPrecedentLigneDT = etatActuelDeLaLigneDT;
    }

    if (texte == 0) {

      lcd.print(F("Non"));
    }


    if (texte == 1) {

      lcd.print(F("Oui"));
    }


    if (texte == 1) {
      if (digitalRead(bouton) == 0) {

        song();
        boucle = false;
        mode = 7;
      }
    }

    if (texte == 0) {
      if (digitalRead(bouton) == 0) {

        song();
        boucle = false;
      }
    }
  }
}


void song() {

  playTone(2, 200);
  delay(300);
}