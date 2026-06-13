//---------------------------------------------------------------------------
#ifndef Unit2H
#define Unit2H
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <Vcl.Controls.hpp>
#include <Vcl.StdCtrls.hpp>
#include <Vcl.Forms.hpp>
#include <Vcl.Dialogs.hpp>
#include <Vcl.ExtCtrls.hpp>
#include <Vcl.Imaging.pngimage.hpp>
#include <Vcl.StdCtrls.hpp>
//---------------------------------------------------------------------------
class TForm2 : public TForm
{
__published:
	// ── Шляхи до файлів ─────────────────────────────────────────
	TEdit       *EditInputPath;   // Шлях файлу для шифрування
	TEdit       *EditOutputPath;  // Шлях збереження
	TButton     *BtnBrowseInput;  // "Знайти" (вхід)
	TButton     *BtnBrowseOutput; // "Знайти" (вихід)
	TButton     *BtnCrypt;
	TLabel *Label1;
	TLabel *Label2;
	TLabel *Label3;
	TLabel *Label4;
	TLabel *Label5;
	TLabel *Label7;
	TLabel *Label8;
	TImage *Image1;
	TPanel *Panel1;
	TPanel *Panel3;
	// ── Ключ ────────────────────────────────────────────────────
	TEdit       *EditKey;
	TListBox *MemoLog;          // Текст — TXT
	TRadioButton *rbJPG;          // Фото — JPG
	TRadioButton *rbPNG;          // Фото — PNG

	// ── Алгоритм (RadioButton) ──────────────────────────────────
	TRadioButton *rbVigenere;     // Vigenere
	TRadioButton *rbRSA;          // RSA

	// ── Кнопки ──────────────────────────────────────────────────


	// ── Діалоги ─────────────────────────────────────────────────
	TOpenDialog *OpenDialog1;
	TSaveDialog *SaveDialog1;
	TSaveDialog *SaveDialog2;
	TButton *Button1;
	TRadioButton *rbTXT;
	TLabel *Label6;

	void __fastcall BtnCryptClick(TObject *Sender);
	void __fastcall iftxtClick(TObject *Sender);
	void __fastcall ifjpgClick(TObject *Sender);
	void __fastcall ifpngClick(TObject *Sender);
	void __fastcall rsaClick(TObject *Sender);
	void __fastcall vigenereClick(TObject *Sender);
	void __fastcall Button8Click(TObject *Sender);
	void __fastcall BtnBrowseInputClick(TObject *Sender);
	void __fastcall BtnBrowseOutputClick(TObject *Sender);
	void __fastcall Button1Click(TObject *Sender);

private:
public:
	__fastcall TForm2(TComponent* Owner);
};
//---------------------------------------------------------------------------
extern PACKAGE TForm2 *Form2;
//---------------------------------------------------------------------------
#endif
