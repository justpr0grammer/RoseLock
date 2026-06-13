//---------------------------------------------------------------------------

#include <vcl.h>
#pragma hdrstop

#include "Unit7.h"
#include "Unit8.h"

//---------------------------------------------------------------------------

#pragma package(smart_init)
#pragma resource "*.dfm"

TForm7 *Form7;

//---------------------------------------------------------------------------

__fastcall TForm7::TForm7(TComponent* Owner)
    : TForm(Owner)
{
    Correct_pass = "admin";
}

//---------------------------------------------------------------------------

void __fastcall TForm7::Button1Click(TObject *Sender)
{
    String Correct_login = "JSDOX";

    String entered_login = Edit1->Text;
    String entered_pass  = Edit2->Text;

    if (Correct_login == entered_login &&
        Correct_pass == entered_pass)
    {
        Form7->Hide();
        Form8->Show();

        Edit1->Text = "";
        Edit2->Text = "";
    }
    else
    {
        ShowMessage("Невірний логін або пароль");
    }
}

//---------------------------------------------------------------------------

void __fastcall TForm7::Button2Click(TObject *Sender)
{
    Form7->Close();
}

//---------------------------------------------------------------------------
