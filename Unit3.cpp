//---------------------------------------------------------------------------

#include <vcl.h>
#pragma hdrstop
#include <ShellAPI.hpp>
#include "Unit3.h"
#include "Unit4.h"
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"
TForm3 *Form3;
//---------------------------------------------------------------------------
__fastcall TForm3::TForm3(TComponent* Owner)
	: TForm(Owner)
{
}
//---------------------------------------------------------------------------
void __fastcall TForm3::Button1Click(TObject *Sender)
{
	Form3 ->Close();
	Form4 ->Show();
}
//---------------------------------------------------------------------------

void __fastcall TForm3::Button2Click(TObject *Sender)
{
ShellExecute(
    NULL,
    L"open",
    L"https://google.com",
    NULL,
    NULL,
    SW_SHOWNORMAL
);
}
//---------------------------------------------------------------------------

