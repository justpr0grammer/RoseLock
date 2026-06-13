//---------------------------------------------------------------------------

#include <vcl.h>
#pragma hdrstop
#include "Unit1.h"

#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <algorithm>
//---------------------------------------------------------------------------

#pragma package(smart_init)
#pragma resource "*.dfm"

TForm1 *Form1;

typedef unsigned long long ull;

//---------------------------------------------------------------------------
// КЛАС ДЛЯ РОБОТИ З ФАЙЛАМИ
//---------------------------------------------------------------------------
class TFileService {
public:
	static std::vector<unsigned char> ReadBinary(const std::string& path) {
		std::ifstream f(path, std::ios::binary | std::ios::ate);
		if (!f)
			throw std::runtime_error("Не вдалося відкрити файл: " + path);

		std::streamsize size = f.tellg();
		if (size < 0)
			throw std::runtime_error("Не вдалося визначити розмір файлу: " + path);

		std::vector<unsigned char> data((size_t)size);
		f.seekg(0, std::ios::beg);

		if (size > 0 && !f.read(reinterpret_cast<char*>(data.data()), size))
			throw std::runtime_error("Помилка читання файлу: " + path);

		return data;
	}

	static void WriteBinary(const std::string& path, const std::vector<unsigned char>& data) {
		std::ofstream f(path, std::ios::binary);
		if (!f)
			throw std::runtime_error("Не вдалося записати файл: " + path);

		if (!data.empty())
			f.write(reinterpret_cast<const char*>(data.data()), data.size());
	}
};

//---------------------------------------------------------------------------
// БАЗОВИЙ ІНТЕРФЕЙС ДЛЯ АЛГОРИТМІВ РОЗШИФРУВАННЯ
//---------------------------------------------------------------------------
class IDecryptor {
public:
	virtual ~IDecryptor() {}
	virtual std::vector<unsigned char> DecryptText(const std::vector<unsigned char>& data) = 0;
	virtual std::vector<unsigned char> DecryptImage(const std::vector<unsigned char>& data, size_t headerSize) = 0;
};

//---------------------------------------------------------------------------
// VIGENERE
//---------------------------------------------------------------------------
class TVigenereDecryptor : public IDecryptor {
private:
	std::string key;

	static bool IsLatin(char c) {
		return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
	}

	static bool IsUpper(char c) {
		return c >= 'A' && c <= 'Z';
	}

	static std::string SanitizeKey(const std::string& rawKey) {
		std::string result;
		result.reserve(rawKey.size());

		for (unsigned char c : rawKey) {
			if (c >= 'a' && c <= 'z')
				result += (char)(c - 32);
			else if (c >= 'A' && c <= 'Z')
				result += (char)c;
		}

		return result;
	}

public:
	TVigenereDecryptor(const std::string& rawKey) {
		key = SanitizeKey(rawKey);
		if (key.empty())
			throw std::runtime_error("Ключ не містить латинських літер!");
	}

	const std::string& GetKey() const {
		return key;
	}

	std::vector<unsigned char> DecryptText(const std::vector<unsigned char>& data) override {
		std::vector<unsigned char> result;
		result.reserve(data.size());

		size_t ki = 0;
		const size_t keySize = key.size();

		for (unsigned char ch : data) {
			char c = (char)ch;

			if (IsLatin(c)) {
				int shift = key[ki++ % keySize] - 'A';

				if (IsUpper(c))
					c = (c - 'A' - shift + 26) % 26 + 'A';
				else
					c = (c - 'a' - shift + 26) % 26 + 'a';
			}

			result.push_back((unsigned char)c);
		}

		return result;
	}

	std::vector<unsigned char> DecryptImage(const std::vector<unsigned char>& data, size_t headerSize) override {
		if (data.size() <= headerSize)
			throw std::runtime_error("Файл занадто малий");

		std::vector<unsigned char> result(data); // копія один раз, без окремого body-вектора
		const size_t keySize = key.size();

		for (size_t i = headerSize; i < result.size(); ++i)
			result[i] = result[i] ^ (unsigned char)key[(i - headerSize) % keySize];

		return result;
	}
};

//---------------------------------------------------------------------------
// RSA
//---------------------------------------------------------------------------
class TRsaDecryptor : public IDecryptor {
private:
	ull d;
	ull n;

	static ull AddMod(ull a, ull b, ull mod) {
		// Безпечне додавання по модулю без переповнення ull
		if (a >= mod - b)
			return a - (mod - b);
		return a + b;
	}

	static ull MulMod(ull a, ull b, ull mod) {
		ull result = 0;
		a %= mod;

		while (b > 0) {
			if (b & 1)
				result = AddMod(result, a, mod);

			b >>= 1;
			if (b)
				a = AddMod(a, a, mod);
		}

		return result;
	}

	static ull PowMod(ull base, ull exp, ull mod) {
		ull result = 1;
		base %= mod;

		while (exp > 0) {
			if (exp & 1)
				result = MulMod(result, base, mod);

			base = MulMod(base, base, mod);
			exp >>= 1;
		}

		return result;
	}

	static ull ReadUllLE(const std::vector<unsigned char>& data, size_t pos) {
		ull value = 0;
		for (int b = 0; b < 8; ++b)
			value |= ((ull)data[pos + b]) << (b * 8);
		return value;
	}

public:
	TRsaDecryptor(ull privateD, ull moduleN) : d(privateD), n(moduleN) {
		if (d == 0 || n == 0)
			throw std::runtime_error("RSA ключ не може містити нульові значення!");
	}

	std::vector<unsigned char> DecryptText(const std::vector<unsigned char>& data) override {
		std::vector<unsigned char> result;
		result.reserve(data.size() / 8);

		for (size_t i = 0; i + 8 <= data.size(); i += 8) {
			ull value = ReadUllLE(data, i);
			result.push_back((unsigned char)PowMod(value, d, n));
		}

		return result;
	}

	std::vector<unsigned char> DecryptImage(const std::vector<unsigned char>& data, size_t headerSize) override {
		if (data.size() <= headerSize)
			throw std::runtime_error("Файл занадто малий");

		std::vector<unsigned char> result;
		result.reserve(headerSize + (data.size() - headerSize) / 8);

		result.insert(result.end(), data.begin(), data.begin() + headerSize);

		for (size_t i = headerSize; i + 8 <= data.size(); i += 8) {
			ull value = ReadUllLE(data, i);
			result.push_back((unsigned char)PowMod(value, d, n));
		}

		return result;
	}
};

//---------------------------------------------------------------------------
// КОНТРОЛЕР ФОРМИ
//---------------------------------------------------------------------------
class TDecryptController {
private:
	TForm1* form;

	void Log(const String& msg) {
		form->MemoLog->Items->Add(msg);
	}

	std::string GetInputPath() const {
		return AnsiString(form->EditInputPath->Text).c_str();
	}

	std::string GetOutputPath() const {
		return AnsiString(form->EditOutputPath->Text).c_str();
	}

	std::string GetVigenereKey() const {
		return AnsiString(form->Edit1->Text).c_str();
	}

	std::string GetRsaKey() const {
		return AnsiString(form->Edit2->Text).c_str();
	}

	bool IsText() const {
		return form->rbTXT->Checked;
	}

	size_t GetHeaderSize() const {
		return form->rbPNG->Checked ? 8 : 2;
	}

	std::string MakeOutputPath(const std::string& inputPath) const {
		std::string ext = "_dec";

		if (form->rbTXT->Checked)
			ext = "_dec.txt";
		else if (form->rbPNG->Checked)
			ext = "_dec.png";
		else if (form->rbJPG->Checked)
			ext = "_dec.jpg";

		size_t dot = inputPath.find_last_of('.');
		return (dot != std::string::npos ? inputPath.substr(0, dot) : inputPath) + ext;
	}

	void ParseRsaKey(const std::string& keyStr, ull& d, ull& n) const {
		size_t colon = keyStr.find(':');

		if (colon == std::string::npos)
			throw std::runtime_error("Невірний формат! Введіть у форматі: d:n");

		try {
			d = std::stoull(keyStr.substr(0, colon));
			n = std::stoull(keyStr.substr(colon + 1));
		}
		catch (...) {
			throw std::runtime_error("Помилка зчитування RSA ключа!");
		}
	}

public:
	TDecryptController(TForm1* owner) : form(owner) {}

	void Run() {
		form->MemoLog->Items->Clear();

		std::string inputPath = GetInputPath();
		std::string outputPath = GetOutputPath();

		if (inputPath.empty()) {
			Log("Вкажіть шлях до зашифрованого файлу!");
			return;
		}

		if (outputPath.empty()) {
			outputPath = MakeOutputPath(inputPath);
			form->EditOutputPath->Text = String(outputPath.c_str());
		}

		try {
			std::vector<unsigned char> inputData = TFileService::ReadBinary(inputPath);
			std::vector<unsigned char> outputData;

			if (form->rbVigenere->Checked) {
				std::string key = GetVigenereKey();

				if (key.empty()) {
					Log("Введіть ключ шифрування!");
					return;
				}

				TVigenereDecryptor decryptor(key);
				Log("Ключ: " + String(decryptor.GetKey().c_str()));

				if (IsText())
					outputData = decryptor.DecryptText(inputData);
				else
					outputData = decryptor.DecryptImage(inputData, GetHeaderSize());
			}
			else if (form->rsa->Checked) {
				std::string keyStr = GetRsaKey();

				if (keyStr.empty()) {
					Log("Введіть RSA ключ у поле 'Ключ n' у форматі: d:n");
					return;
				}

				ull d = 0;
				ull n = 0;
				ParseRsaKey(keyStr, d, n);

				Log("d = " + String((__int64)d));
				Log("n = " + String((__int64)n));

				TRsaDecryptor decryptor(d, n);

				if (IsText())
					outputData = decryptor.DecryptText(inputData);
				else
					outputData = decryptor.DecryptImage(inputData, GetHeaderSize());
			}
			else {
				Log("Оберіть метод розшифрування!");
				return;
			}

			TFileService::WriteBinary(outputPath, outputData);

			Log("Розмір вхідного файлу: " + IntToStr((int)inputData.size()) + " байт");
			Log("Розмір результату: " + IntToStr((int)outputData.size()) + " байт");
			Log("Збережено: " + String(outputPath.c_str()));
			Log("*** ГОТОВО! ***");
		}
		catch (const std::exception& ex) {
			Log("Помилка: " + String(ex.what()));
		}
	}
};

//---------------------------------------------------------------------------

__fastcall TForm1::TForm1(TComponent* Owner)
	: TForm(Owner)
{
}

//---------------------------------------------------------------------------

void __fastcall TForm1::BtnBrowseInputClick(TObject *Sender)
{
	OpenDialog1->Title = "Вибір зашифрованого файлу";

	if (rbTXT->Checked)
		OpenDialog1->Filter = "Text files (*.txt)|*.txt";
	else if (rbJPG->Checked)
		OpenDialog1->Filter = "JPEG files (*.jpg;*.jpeg)|*.jpg;*.jpeg";
	else if (rbPNG->Checked)
		OpenDialog1->Filter = "PNG files (*.png)|*.png";
	else
		OpenDialog1->Filter = "All files (*.*)|*.*";

	if (OpenDialog1->Execute())
		EditInputPath->Text = OpenDialog1->FileName;
}

//---------------------------------------------------------------------------

void __fastcall TForm1::BtnBrowseOutputClick(TObject *Sender)
{
	SaveDialog1->Title = "Шлях збереження розшифрованого файлу";

	if (rbTXT->Checked)
		SaveDialog1->Filter = "Text files (*.txt)|*.txt";
	else if (rbJPG->Checked)
		SaveDialog1->Filter = "JPEG files (*.jpg)|*.jpg";
	else if (rbPNG->Checked)
		SaveDialog1->Filter = "PNG files (*.png)|*.png";
	else
		SaveDialog1->Filter = "All files (*.*)|*.*";

	if (SaveDialog1->Execute())
		EditOutputPath->Text = SaveDialog1->FileName;
}

//---------------------------------------------------------------------------

void __fastcall TForm1::BtnDeCryptClick(TObject *Sender)
{
	TDecryptController controller(this);
	controller.Run();
}

//---------------------------------------------------------------------------
