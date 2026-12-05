#pragma once
#include "../core/Estado.h"
void iniciarServo();
bool comenzarCiclo(TipoCiclo tipo);
void actualizarServo();
void aplicarPosicionCerrada();
bool posicionarServoParaPrueba(bool abierto); // Diagnostico: requiere servo en reposo.
