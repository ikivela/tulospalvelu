// Pekka Pirila's sports timekeeping program (Finnish: tulospalveluohjelma)
// Copyright (C) 2015 Pekka Pirila

// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.

// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.

// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.

// Issue #51: the relay course id (osrec::hajonta) grew from HAJONTA_V520 (8)
// to HAJONTA (20) characters. A KILP.DAT written by version 5.20 or earlier
// is detected from its header and converted when the competition is opened
// (Juk/vdat.cpp tunnistaHajontaPituus, muunnaHajontaPituus).
//
// The old leg layout is written out here field by field, as in version 5.20,
// so the test does not reuse the conversion's own offset arithmetic.

#include "../doctest.h"
#include "../fixtures/TpCore.h"
#include "../../Juk/VDeclare.h"
#include "../fixtures/VFixture.h"

namespace {

#pragma pack(push, 1)
// One leg on disk in version 5.20 (Juk/VDef.h osrec with HAJONTA 8),
// without the split times that follow it.
struct osrecV520 {
	char nimi[OSNIMIL+1];
	INT32 lisno;
	char osseura[OSSEURAL+1];
	char arvo[LARVO+1];
	char hajonta[HAJONTA_V520+1];
	INT32 badge[2];
	char laina[2];
	char selitys[SELITYS+1];
	char piikit;
	char luonne;
	char ratk_1;
	char myonto;
	char ratk_2;
	char uusi;
	char seuranta;
	UINT16 kone;
	INT16 ossija;
	INT32 ylahto;
	UINT8 lahtolaji;
	char keskhyl;
	char ampsakot[LSAKOT+1];
	INT32 sakko;
};
struct vaV520 {
	INT32 aika;
	INT16 sija;
};
#pragma pack(pop)

const char *const KURSSI8 = "ABCDEFGH";

int vanhaOsLen()
{
	return (int) sizeof(osrecV520) + (kilpparam.valuku + 1) * (int) sizeof(vaV520);
}

int vanhaRecLen()
{
	return kilpparam.kilprecsize0 + kilpparam.n_os * vanhaOsLen();
}

// Fills one old-layout record: base part from k, leg os gets distinct values.
void teeVanhaTietue(char *buf, kilptietue &k, int kno)
{
	memset(buf, 0, vanhaRecLen());
	k.nollaa();
	k.kilpno = (INT16) kno;
	k.sarja = 1;
	memcpy(buf, &k, kilpparam.kilprecsize0);
	for (int os = 0; os < kilpparam.n_os; os++) {
		char *p = buf + kilpparam.kilprecsize0 + os * vanhaOsLen();
		osrecV520 *o = (osrecV520 *) p;
		sprintf(o->nimi, "Nimi %d-%d", kno, os);
		o->lisno = 1000 * kno + os;
		strcpy(o->osseura, "Seura");
		strcpy(o->hajonta, KURSSI8);
		o->hajonta[0] = (char) ('A' + os);
		o->badge[0] = 500000 + kno * 10 + os;
		o->badge[1] = 7;
		o->laina[0] = 'L';
		o->seuranta = 'S';
		o->kone = 0x4142;
		o->ossija = (INT16) (os + 1);
		o->ylahto = 36000 + os;
		o->lahtolaji = 2;
		o->keskhyl = '-';
		strcpy(o->ampsakot, "12");
		o->sakko = 30 + os;
		vaV520 *va = (vaV520 *) (p + sizeof(osrecV520));
		for (int i = 0; i <= kilpparam.valuku; i++) {
			va[i].aika = 100000 * (os + 1) + i;
			va[i].sija = (INT16) (i + 3);
			}
		}
}

void tarkistaTietue(kilptietue &k, int kno)
{
	CHECK(k.kilpno == kno);
	CHECK(k.sarja == 1);
	for (int os = 0; os < kilpparam.n_os; os++) {
		char nimi[60], kurssi[HAJONTA+1];
		osrec &o = k.ostiet[os];
		sprintf(nimi, "Nimi %d-%d", kno, os);
		strcpy(kurssi, KURSSI8);
		kurssi[0] = (char) ('A' + os);
		CHECK(strcmp(o.nimi, nimi) == 0);
		CHECK(o.lisno == 1000 * kno + os);
		CHECK(strcmp(o.osseura, "Seura") == 0);
		CHECK(strcmp(o.hajonta, kurssi) == 0);
		for (int i = (int) strlen(kurssi); i <= HAJONTA; i++)
			CHECK(o.hajonta[i] == 0);
		CHECK(o.badge[0] == 500000 + kno * 10 + os);
		CHECK(o.badge[1] == 7);
		CHECK(o.laina[0] == 'L');
		CHECK(o.seuranta == 'S');
		CHECK(o.kone == 0x4142);
		CHECK(o.ossija == os + 1);
		CHECK(o.ylahto == 36000 + os);
		CHECK(o.lahtolaji == 2);
		CHECK(o.keskhyl == '-');
		CHECK(strcmp(o.ampsakot, "12") == 0);
		CHECK(o.sakko == 30 + os);
		for (int i = 0; i <= kilpparam.valuku; i++) {
			CHECK(o.va[i].aika == 100000 * (os + 1) + i);
			CHECK(o.va[i].sija == i + 3);
			}
		}
}

// Writes a data file of nrec records (record 0 is the dbboxm header) in the
// old layout. int2 is the record count the header claims.
void kirjoitaVanhaTiedosto(const char *nimi, int nrec, int int2)
{
	char *buf = (char *) calloc(vanhaRecLen(), 1);
	REQUIRE(buf != NULL);
	FILE *fl = fopen(nimi, "wb");
	REQUIRE(fl != NULL);
	// Header: firstfree, numberfree, int1, int2 as 16-bit values (tacompress)
	unsigned short *otsikko = (unsigned short *) buf;
	otsikko[0] = 0xffff;
	otsikko[1] = 0;
	otsikko[2] = 0;
	otsikko[3] = (unsigned short) int2;
	REQUIRE(fwrite(buf, vanhaRecLen(), 1, fl) == 1);
	kilptietue k;
	for (int r = 1; r < nrec; r++) {
		teeVanhaTietue(buf, k, r);
		REQUIRE(fwrite(buf, vanhaRecLen(), 1, fl) == 1);
		}
	fclose(fl);
	free(buf);
}

void alusta()
{
	tpv::initBase();
	kilpparam.n_os = 3;
	kilpparam.n_os_akt = 3;
	kilpparam.valuku = 2;
	tpv::computeRecordSizes();
}

}  // namespace

// Control: the layout written above is version 5.20's (OSRECSIZE0 148 bytes,
// doc/arkkitehtuuri/tiedostomuodot.md) and differs from the current one only
// by the longer course id field.
TEST_CASE("Issue 51 control: old and new relay leg layouts")
{
	alusta();
	CHECK(HAJONTA == 20);
	CHECK(sizeof(osrecV520) == 148);
	CHECK(kilpparam.osrecsize0 == (int) sizeof(osrecV520) + HAJONTA - HAJONTA_V520);
	CHECK(osRecLenHaj(HAJONTA_V520) == vanhaOsLen());
	CHECK(kilpRecLenHaj(HAJONTA_V520) == vanhaRecLen());
	CHECK(kilpRecLenHaj(HAJONTA) == kilpparam.kilprecsize);
	ratatp rt;
	CHECK(sizeof(rt.tunnus) / sizeof(wchar_t) == HAJONTA + 1);
}

TEST_CASE("Issue 51: one old record converts field by field")
{
	alusta();
	char *vanha = (char *) calloc(vanhaRecLen(), 1);
	char *uusi = (char *) calloc(kilpparam.kilprecsize, 1);
	REQUIRE(vanha != NULL);
	REQUIRE(uusi != NULL);
	kilptietue k;
	teeVanhaTietue(vanha, k, 12);
	muunnaKilpTietueHaj(uusi, vanha, HAJONTA_V520);
	kilptietue k2;
	k2.unpack(uusi);
	tarkistaTietue(k2, 12);

	// A course id of the full new length survives pack and unpack.
	wchar_t pitka[] = L"ABCDEFGHIJKLMNOPQRST";
	CHECK(k2.setHajonta(0, pitka) == 0);
	char *buf = (char *) calloc(kilpparam.kilprecsize, 1);
	REQUIRE(buf != NULL);
	k2.pack(buf);
	kilptietue k3;
	k3.unpack(buf);
	wchar_t luettu[HAJONTA+1];
	CHECK(wcscmp(k3.Hajonta(0, luettu), pitka) == 0);
	CHECK(k3.ostiet[0].badge[0] == k2.ostiet[0].badge[0]);
	// One character more does not fit and is reported.
	CHECK(k2.setHajonta(0, L"ABCDEFGHIJKLMNOPQRSTU") != 0);
	free(buf);
	free(uusi);
	free(vanha);
}

TEST_CASE("Issue 51: old KILP.DAT is detected and converted before it is opened")
{
	REQUIRE(tp::sandboxOk());
	alusta();
	const int nrec = 5;
	kirjoitaVanhaTiedosto(dataf2name, nrec, nrec);
	REQUIRE(tp::fileSize(dataf2name) == (long long) nrec * vanhaRecLen());

	CHECK(tunnistaHajontaPituus(dataf2name) == HAJONTA_V520);
	char varmistus[260] = "";
	REQUIRE(muunnaHajontaPituus(dataf2name, HAJONTA_V520, varmistus, sizeof(varmistus)) == 0);

	char odotettu[260];
	sprintf(odotettu, "%s.haj8", dataf2name);
	CHECK(strcmp(varmistus, odotettu) == 0);
	CHECK(tp::fileSize(varmistus) == (long long) nrec * vanhaRecLen());
	CHECK(tp::fileSize(dataf2name) == (long long) nrec * kilpparam.kilprecsize);
	CHECK(tunnistaHajontaPituus(dataf2name) == HAJONTA);
	CHECK(tunnistaHajontaPituus(varmistus) == HAJONTA_V520);

	REQUIRE(openfile(&datf2, dataf2name, kilpparam.kilprecsize) == 0);
	CHECK((int) datf2.numrec == nrec);
	char *buf = (char *) calloc(kilpparam.kilprecsize, 1);
	REQUIRE(buf != NULL);
	for (int r = 1; r < nrec; r++) {
		REQUIRE(getrec(&datf2, r, buf) == 0);
		kilptietue k;
		k.unpack(buf);
		tarkistaTietue(k, r);
		}
	closefile(&datf2);
	free(buf);
	CHECK(tp::uiMessages().empty());

	// A second conversion keeps the first backup and uses the next name.
	kirjoitaVanhaTiedosto(dataf2name, 2, 2);
	REQUIRE(muunnaHajontaPituus(dataf2name, HAJONTA_V520, varmistus, sizeof(varmistus)) == 0);
	sprintf(odotettu, "%s.haj8.1", dataf2name);
	CHECK(strcmp(varmistus, odotettu) == 0);
}

TEST_CASE("Issue 51 control: current and unknown files are not converted")
{
	REQUIRE(tp::sandboxOk());
	alusta();
	CHECK(tunnistaHajontaPituus((char *) "EI_OLE.DAT") == 0);

	REQUIRE(makefile(&datf2, dataf2name, kilpparam.kilprecsize) == 0);
	closefile(&datf2);
	CHECK(tunnistaHajontaPituus(dataf2name) == HAJONTA);

	// Old layout, but the header count does not match: left to openfile.
	kirjoitaVanhaTiedosto("SEKAVA.DAT", 4, 9);
	CHECK(tunnistaHajontaPituus((char *) "SEKAVA.DAT") == 0);

	// Header count one too small (accepted by openfile in dbbox1.cpp).
	kirjoitaVanhaTiedosto("YKSIPOIS.DAT", 4, 3);
	CHECK(tunnistaHajontaPituus((char *) "YKSIPOIS.DAT") == HAJONTA_V520);
}
