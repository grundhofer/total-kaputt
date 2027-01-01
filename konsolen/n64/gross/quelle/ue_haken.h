/* Wird jeder Quelle vorgeschaltet: verbindet level/uebergabe.c mit der Anzeige */
#pragma once
void m_stueck(unsigned char k, const unsigned short *zellen, unsigned short n);
void m_kruemel(const unsigned short *zellen, unsigned short n);
#define UE_STUECK(k, z, n) m_stueck(k, z, n)
#define UE_KRUEMEL(z, n) m_kruemel(z, n)
