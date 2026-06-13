//---------------------------------------------------------------------------

#include <vcl.h>
#pragma hdrstop

#include "Unit3.h"
#include "Unit4.h"
#include "Unit7.h"

//---------------------------------------------------------------------------

#pragma package(smart_init)
#pragma resource "*.dfm"

TForm4 *Form4;

//---------------------------------------------------------------------------

__fastcall TForm4::TForm4(TComponent* Owner)
    : TForm(Owner)
{
}

//---------------------------------------------------------------------------

void __fastcall TForm4::Button1Click(TObject *Sender)
{
    String correct_pass = Form7->Correct_pass;

    String old_pass = Edit1->Text;

    if (correct_pass == old_pass)
    {
        String new_pass    = Edit2->Text;
        String repeat_pass = Edit3->Text;

        if (new_pass == repeat_pass)
        {
            // Змінюємо пароль
            Form7->Correct_pass = new_pass;

            ShowMessage("Пароль збережено");

            Form4->Close();
            Form3->Show();
        }
        else
        {
            ShowMessage("Новий пароль не співпадає");

            Edit2->Text = "";
            Edit3->Text = "";
        }
    }
    else
    {
        ShowMessage("Старий пароль невірний");

        Edit1->Text = "";
    }
}

//---------------------------------------------------------------------------
