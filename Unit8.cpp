//---------------------------------------------------------------------------

#include <vcl.h>
#pragma hdrstop
#include <ShellAPI.hpp>
#include "Unit7.h"
#include "Unit8.h"
#include "Unit1.h"
#include "Unit2.h"
#include "Unit3.h"
#include "Unit4.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TForm8 *Form8;
//---------------------------------------------------------------------------
__fastcall TForm8::TForm8(TComponent* Owner)
	: TForm(Owner)
{
}
//---------------------------------------------------------------------------
void __fastcall TForm8::Button5Click(TObject *Sender)
{
	Form8->Hide();
	Form7->Show();
	Form3->Hide();
	Form2->Hide();
	Form1->Hide();
	Form4->Hide();
}
//---------------------------------------------------------------------------

void __fastcall TForm8::Button1Click(TObject *Sender)
{
	Form2->Show();
}
//---------------------------------------------------------------------------

void __fastcall TForm8::Button2Click(TObject *Sender)
{
	Form1->Show();
}
//---------------------------------------------------------------------------

void __fastcall TForm8::Button4Click(TObject *Sender)
{
	Form3->Show();

}
//---------------------------------------------------------------------------


void __fastcall TForm8::FormCreate(TObject *Sender)
{
	String login = Form7->Correct_login;
	Label2->Caption = login;
}
//---------------------------------------------------------------------------

