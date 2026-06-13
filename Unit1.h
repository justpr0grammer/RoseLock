//---------------------------------------------------------------------------
#ifndef Unit1H
#define Unit1H
//---------------------------------------------------------------------------
#include <System.Classes.hpp>
#include <Vcl.Controls.hpp>
#include <Vcl.StdCtrls.hpp>
#include <Vcl.Forms.hpp>
#include <Vcl.Dialogs.hpp>
#include <Vcl.ExtCtrls.hpp>
#include <Vcl.Imaging.pngimage.hpp>
//---------------------------------------------------------------------------
class TForm1 : public TForm
{
__published:
    // ── Шляхи до файлів ─────────────────────────────────────────  // "Знайти" (вхід)        // "Шифрувати"

    // ── Діалоги ─────────────────────────────────────────────────
    TOpenDialog *OpenDialog1;
    TSaveDialog *SaveDialog1;
	TListBox *MemoLog;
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
	TEdit *EditInputPath;
	TEdit *EditOutputPath;
	TButton *BtnBrowseInput;
	TButton *BtnBrowseOutput;
	TButton *BtnDeCrypt;
	TRadioButton *rbJPG;
	TRadioButton *rbPNG;
	TRadioButton *rsa;
	TRadioButton *rbVigenere;
	TEdit *Edit1;
	TLabel *Label9;
	TLabel *Label10;
	TEdit *Edit2;
	TRadioButton *rbTXT;
	TLabel *Label6;
	void __fastcall BtnBrowseInputClick(TObject *Sender);
	void __fastcall BtnBrowseOutputClick(TObject *Sender);
	void __fastcall BtnDeCryptClick(TObject *Sender);

private:
public:
	__fastcall TForm1(TComponent* Owner);
};
//---------------------------------------------------------------------------
extern PACKAGE TForm1 *Form1;
//---------------------------------------------------------------------------
#endif
