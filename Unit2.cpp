//---------------------------------------------------------------------------
#include <vcl.h>
#pragma hdrstop
#include "Unit2.h"

#include <fstream>
#include <vector>
#include <string>
#include <stdexcept>
#include <ctime>
#include <cstdlib>
#include <algorithm>
#include <Vcl.Clipbrd.hpp>
//---------------------------------------------------------------------------
#pragma package(smart_init)
#pragma resource "*.dfm"

TForm2 *Form2;

typedef unsigned long long ull;

//---------------------------------------------------------------------------
// Модель RSA-ключа
//---------------------------------------------------------------------------
struct TRsaKey {
	ull e;
	ull d;
	ull n;
};

static TRsaKey RsaKeys = {0, 0, 0};

//---------------------------------------------------------------------------
// Логування
//---------------------------------------------------------------------------
class TLogger {
public:
	static void Write(const String& msg) {
		if (Form2 && Form2->MemoLog)
			Form2->MemoLog->Items->Add(msg);
	}
};

//---------------------------------------------------------------------------
// Робота з файлами
//---------------------------------------------------------------------------
class TFileService {
public:
	static std::vector<unsigned char> ReadBinary(const std::string& path) {
		std::ifstream f(path.c_str(), std::ios::binary | std::ios::ate);
		if (!f)
			throw std::runtime_error("Не вдалося відкрити файл: " + path);

		std::streamsize size = f.tellg();
		if (size < 0)
			throw std::runtime_error("Не вдалося визначити розмір файлу: " + path);

		f.seekg(0, std::ios::beg);

		std::vector<unsigned char> data((size_t)size);
		if (size > 0 && !f.read(reinterpret_cast<char*>(&data[0]), size))
			throw std::runtime_error("Помилка читання файлу: " + path);

		return data;
	}

	static void WriteBinary(const std::string& path, const std::vector<unsigned char>& data) {
		std::ofstream f(path.c_str(), std::ios::binary);
		if (!f)
			throw std::runtime_error("Не вдалося записати файл: " + path);

		if (!data.empty())
			f.write(reinterpret_cast<const char*>(&data[0]), (std::streamsize)data.size());
	}
};

//---------------------------------------------------------------------------
// Перевірка типу файлу
//---------------------------------------------------------------------------
class TFileTypeChecker {
public:
	static bool IsPNG(const std::vector<unsigned char>& d) {
		return d.size() >= 8 &&
			d[0] == 0x89 && d[1] == 'P' && d[2] == 'N' && d[3] == 'G';
	}

	static bool IsJPEG(const std::vector<unsigned char>& d) {
		return d.size() >= 3 &&
			d[0] == 0xFF && d[1] == 0xD8 && d[2] == 0xFF;
	}

	static void ValidateImage(const std::vector<unsigned char>& data, bool png, bool jpg) {
		if (png && !IsPNG(data))
			throw std::runtime_error("Не валідний PNG!");

		if (jpg && !IsJPEG(data))
			throw std::runtime_error("Не валідний JPEG!");
	}
};

//---------------------------------------------------------------------------
// Робота з ключем Віженера
//---------------------------------------------------------------------------
class TVigenereKey {
public:
	static std::string Sanitize(const std::string& key) {
		std::string result;
		result.reserve(key.size());

		for (size_t i = 0; i < key.size(); ++i) {
			unsigned char c = (unsigned char)key[i];

			if (c >= 'a' && c <= 'z')
				result += (char)(c - 32);
			else if (c >= 'A' && c <= 'Z')
				result += (char)c;
		}

		return result;
	}

	static void Validate(const std::string& key) {
		if (key.empty())
			throw std::runtime_error("Ключ не містить латинських літер!");
	}
};

//---------------------------------------------------------------------------
// Віженер
//---------------------------------------------------------------------------
class TVigenereCipher {
private:
	static bool IsLatin(char c) {
		return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
	}

	static bool IsUpper(char c) {
		return c >= 'A' && c <= 'Z';
	}

public:
	static std::string EncryptText(const std::string& text, const std::string& rawKey) {
		std::string key = TVigenereKey::Sanitize(rawKey);
		TVigenereKey::Validate(key);

		std::string result;
		result.reserve(text.size());

		size_t ki = 0;
		const size_t keySize = key.size();

		for (size_t i = 0; i < text.size(); ++i) {
			char c = text[i];

			if (IsLatin(c)) {
				int shift = key[ki++ % keySize] - 'A';
				c = IsUpper(c)
					? (char)((c - 'A' + shift) % 26 + 'A')
					: (char)((c - 'a' + shift) % 26 + 'a');
			}

			result += c;
		}

		return result;
	}

	static std::string DecryptText(const std::string& text, const std::string& rawKey) {
		std::string key = TVigenereKey::Sanitize(rawKey);
		TVigenereKey::Validate(key);

		std::string result;
		result.reserve(text.size());

		size_t ki = 0;
		const size_t keySize = key.size();

		for (size_t i = 0; i < text.size(); ++i) {
			char c = text[i];

			if (IsLatin(c)) {
				int shift = key[ki++ % keySize] - 'A';
				c = IsUpper(c)
					? (char)((c - 'A' - shift + 26) % 26 + 'A')
					: (char)((c - 'a' - shift + 26) % 26 + 'a');
			}

			result += c;
		}

		return result;
	}

	static std::vector<unsigned char> ProcessImage(
		const std::vector<unsigned char>& data,
		const std::string& rawKey,
		size_t headerSize
	) {
		std::string key = TVigenereKey::Sanitize(rawKey);
		TVigenereKey::Validate(key);

		if (data.size() <= headerSize)
			throw std::runtime_error("Файл занадто малий");

		std::vector<unsigned char> result(data);
		const size_t keySize = key.size();

		for (size_t i = headerSize; i < result.size(); ++i)
			result[i] = result[i] ^ (unsigned char)key[(i - headerSize) % keySize];

		return result;
	}
};

//---------------------------------------------------------------------------
// RSA математика
//---------------------------------------------------------------------------
class TRsaMath {
public:
	static ull Gcd(ull a, ull b) {
		while (b != 0) {
			ull t = b;
			b = a % b;
			a = t;
		}
		return a;
	}

	static ull MulMod(ull a, ull b, ull m) {
		ull result = 0;
		a %= m;

		while (b > 0) {
			if (b & 1) {
				result += a;
				if (result >= m)
					result -= m;
			}

			b >>= 1;

			if (b > 0) {
				a += a;
				if (a >= m)
					a -= m;
			}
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

	static ull ExtGcd(long long a, long long b, long long& x, long long& y) {
		if (a == 0) {
			x = 0;
			y = 1;
			return b;
		}

		long long x1, y1;
		ull g = ExtGcd(b % a, a, x1, y1);
		x = y1 - (b / a) * x1;
		y = x1;
		return g;
	}

	static ull ModInverse(ull e, ull phi) {
		long long x, y;
		ExtGcd((long long)e, (long long)phi, x, y);
		return (x % (long long)phi + phi) % phi;
	}
};

//---------------------------------------------------------------------------
// RSA
//---------------------------------------------------------------------------
class TRsaCipher {
private:
	static bool MillerRabin(ull n, int k = 10) {
		if (n < 2)
			return false;
		if (n == 2 || n == 3)
			return true;
		if (n % 2 == 0)
			return false;

		ull d = n - 1;
		int r = 0;

		while (d % 2 == 0) {
			d /= 2;
			++r;
		}

		for (int i = 0; i < k; ++i) {
			ull a = 2 + (ull)(rand() % (int)(n - 3));
			ull x = TRsaMath::PowMod(a, d, n);

			if (x == 1 || x == n - 1)
				continue;

			bool composite = true;

			for (int j = 0; j < r - 1; ++j) {
				x = TRsaMath::MulMod(x, x, n);

				if (x == n - 1) {
					composite = false;
					break;
				}
			}

			if (composite)
				return false;
		}

		return true;
	}

	static ull GeneratePrime() {
		while (true) {
			ull v = (((ull)rand() << 16) | (ull)rand()) & 0x3FFFFFFF;
			v |= (1ULL << 29) | 1ULL;

			if (MillerRabin(v))
				return v;
		}
	}

public:
	static TRsaKey GenerateKeys() {
		static bool randomReady = false;
		if (!randomReady) {
			srand((unsigned)time(NULL));
			randomReady = true;
		}

		ull p = GeneratePrime();
		ull q = GeneratePrime();

		while (q == p)
			q = GeneratePrime();

		ull n = p * q;
		ull phi = (p - 1) * (q - 1);
		ull e = 65537;

		if (TRsaMath::Gcd(e, phi) != 1) {
			e = 3;
			while (TRsaMath::Gcd(e, phi) != 1)
				e += 2;
		}

		ull d = TRsaMath::ModInverse(e, phi);
		TRsaKey key = {e, d, n};
		return key;
	}

	static std::vector<unsigned char> EncryptTextToBin(
		const std::string& text,
		ull e,
		ull n
	) {
		std::vector<unsigned char> result;
		result.reserve(text.size() * 8);

		for (size_t i = 0; i < text.size(); ++i) {
			ull val = TRsaMath::PowMod((ull)(unsigned char)text[i], e, n);

			for (int b = 0; b < 8; ++b)
				result.push_back((unsigned char)((val >> (b * 8)) & 0xFF));
		}

		return result;
	}

	static std::string DecryptTextFromBin(
		const std::vector<unsigned char>& data,
		ull d,
		ull n
	) {
		std::string result;
		result.reserve(data.size() / 8);

		for (size_t i = 0; i + 8 <= data.size(); i += 8) {
			ull val = 0;

			for (int b = 0; b < 8; ++b)
				val |= ((ull)data[i + b]) << (b * 8);

			result += (char)TRsaMath::PowMod(val, d, n);
		}

		return result;
	}

	static std::vector<unsigned char> EncryptImageBin(
		const std::vector<unsigned char>& data,
		ull e,
		ull n,
		size_t headerSize
	) {
		if (data.size() <= headerSize)
			throw std::runtime_error("Файл занадто малий");

		std::vector<unsigned char> result;
		result.reserve(headerSize + (data.size() - headerSize) * 8);
		result.insert(result.end(), data.begin(), data.begin() + headerSize);

		for (size_t i = headerSize; i < data.size(); ++i) {
			ull val = TRsaMath::PowMod((ull)data[i], e, n);

			for (int b = 0; b < 8; ++b)
				result.push_back((unsigned char)((val >> (b * 8)) & 0xFF));
		}

		return result;
	}

	static std::vector<unsigned char> DecryptImageBin(
		const std::vector<unsigned char>& encData,
		ull d,
		ull n,
		size_t headerSize
	) {
		if (encData.size() <= headerSize)
			throw std::runtime_error("Файл занадто малий");

		std::vector<unsigned char> result;
		result.reserve(headerSize + (encData.size() - headerSize) / 8);
		result.insert(result.end(), encData.begin(), encData.begin() + headerSize);

		for (size_t i = headerSize; i + 8 <= encData.size(); i += 8) {
			ull val = 0;

			for (int b = 0; b < 8; ++b)
				val |= ((ull)encData[i + b]) << (b * 8);

			result.push_back((unsigned char)TRsaMath::PowMod(val, d, n));
		}

		return result;
	}
};

//---------------------------------------------------------------------------
// Контролер форми
//---------------------------------------------------------------------------
class TEncryptController {
private:
	TForm2* Form;

	bool IsText() const { return Form->rbTXT->Checked; }
	bool IsPng()  const { return Form->rbPNG->Checked; }
	bool IsJpg()  const { return Form->rbJPG->Checked; }

	String CurrentFilter() const {
		if (IsText()) return "Text files (*.txt)|*.txt";
		if (IsJpg())  return "JPEG files (*.jpg;*.jpeg)|*.jpg;*.jpeg";
		if (IsPng())  return "PNG files (*.png)|*.png";
		return "All files (*.*)|*.*";
	}

	size_t HeaderSize() const {
		return IsPng() ? 8 : 2;
	}

	std::string BuildOutputPath(const std::string& inputPath) const {
		std::string ext = "_enc";

		if (IsText())
			ext = "_enc.txt";
		else if (IsPng())
			ext = "_enc.png";
		else if (IsJpg())
			ext = "_enc.jpg";

		size_t dot = inputPath.find_last_of('.');
		return (dot != std::string::npos ? inputPath.substr(0, dot) : inputPath) + ext;
	}

	void ValidatePaths(const std::string& inputPath, const std::string& key) const {
		if (inputPath.empty())
			throw std::runtime_error("Вкажіть шлях до вхідного файлу!");

		if (key.empty())
			throw std::runtime_error("Введіть ключ шифрування!");
	}

	void EncryptVigenere(
		const std::string& inputPath,
		const std::string& outputPath,
		const std::string& key
	) {
		std::string cleanKey = TVigenereKey::Sanitize(key);
		TLogger::Write("Ключ (очищений): " + String(cleanKey.c_str()));

		if (IsText()) {
			std::vector<unsigned char> raw = TFileService::ReadBinary(inputPath);
			std::string text(raw.begin(), raw.end());

			TLogger::Write("Оригінал: " + String(text.c_str()));

			std::string encrypted = TVigenereCipher::EncryptText(text, key);
			std::vector<unsigned char> out(encrypted.begin(), encrypted.end());

			TFileService::WriteBinary(outputPath, out);

			TLogger::Write("Зашифровано: " + String(encrypted.c_str()));
			TLogger::Write("Збережено: " + String(outputPath.c_str()));

			std::string decrypted = TVigenereCipher::DecryptText(encrypted, key);
			TLogger::Write("Перевірка: " + String(decrypted.c_str()));
			TLogger::Write(text == decrypted ? "OK: збігається!" : "ПОМИЛКА: не збігається!");
		}
		else {
			std::vector<unsigned char> data = TFileService::ReadBinary(inputPath);
			TFileTypeChecker::ValidateImage(data, IsPng(), IsJpg());

			TLogger::Write("Розмір: " + IntToStr((int)data.size()) + " байт");

			std::vector<unsigned char> encrypted = TVigenereCipher::ProcessImage(data, key, HeaderSize());
			TFileService::WriteBinary(outputPath, encrypted);

			TLogger::Write("Зображення зашифровано -> " + String(outputPath.c_str()));

			std::vector<unsigned char> decrypted = TVigenereCipher::ProcessImage(encrypted, key, HeaderSize());
			TLogger::Write(data == decrypted ? "Перевірка XOR: OK" : "Перевірка XOR: ПОМИЛКА");
		}
	}

	void EncryptRsa(const std::string& inputPath, const std::string& outputPath) {
		TLogger::Write("Генеруємо RSA ключi...");

		RsaKeys = TRsaCipher::GenerateKeys();

		TLogger::Write("e = " + String((__int64)RsaKeys.e));
		TLogger::Write("n = " + String((__int64)RsaKeys.n));
		TLogger::Write("d = " + String((__int64)RsaKeys.d));

		if (IsText()) {
			std::vector<unsigned char> raw = TFileService::ReadBinary(inputPath);
			std::string text(raw.begin(), raw.end());

			TLogger::Write("Оригінал: " + String(text.c_str()));

			std::vector<unsigned char> encrypted =
				TRsaCipher::EncryptTextToBin(text, RsaKeys.e, RsaKeys.n);

			TFileService::WriteBinary(outputPath, encrypted);

			TLogger::Write("Зашифровано (" + IntToStr((int)text.size()) + " символів)");
			TLogger::Write("Збережено: " + String(outputPath.c_str()));

			std::string decrypted = TRsaCipher::DecryptTextFromBin(encrypted, RsaKeys.d, RsaKeys.n);
			TLogger::Write("Перевірка: " + String(decrypted.c_str()));
			TLogger::Write(text == decrypted ? "OK: збігається!" : "ПОМИЛКА: не збігається!");
		}
		else {
			std::vector<unsigned char> data = TFileService::ReadBinary(inputPath);
			TFileTypeChecker::ValidateImage(data, IsPng(), IsJpg());

			TLogger::Write("Розмір: " + IntToStr((int)data.size()) + " байт");
			TLogger::Write("Шифруємо RSA (для великих файлів це повільно)...");

			std::vector<unsigned char> encrypted =
				TRsaCipher::EncryptImageBin(data, RsaKeys.e, RsaKeys.n, HeaderSize());

			TFileService::WriteBinary(outputPath, encrypted);

			TLogger::Write("Зашифровано -> " + String(outputPath.c_str()));
			TLogger::Write("Розмір зашифрованого: " + IntToStr((int)encrypted.size()) + " байт");

			TLogger::Write("Перевіряємо розшифрування...");
			std::vector<unsigned char> decrypted =
				TRsaCipher::DecryptImageBin(encrypted, RsaKeys.d, RsaKeys.n, HeaderSize());

			TLogger::Write(data == decrypted ? "Перевірка RSA: OK" : "Перевірка RSA: ПОМИЛКА");
		}
	}

public:
	TEncryptController(TForm2* form) : Form(form) {}

	void BrowseInput() {
		Form->OpenDialog1->Title = "Вибір файлу для шифрування";
		Form->OpenDialog1->Filter = CurrentFilter();

		if (Form->OpenDialog1->Execute())
			Form->EditInputPath->Text = Form->OpenDialog1->FileName;
	}

	void BrowseOutput() {
		Form->SaveDialog1->Title = "Шлях збереження";
		Form->SaveDialog1->Filter = CurrentFilter();

		if (Form->SaveDialog1->Execute())
			Form->EditOutputPath->Text = Form->SaveDialog1->FileName;
	}

	void Encrypt() {
		Form->MemoLog->Items->Clear();

		std::string inputPath  = AnsiString(Form->EditInputPath->Text).c_str();
		std::string outputPath = AnsiString(Form->EditOutputPath->Text).c_str();
		std::string key        = AnsiString(Form->EditKey->Text).c_str();

		try {
			ValidatePaths(inputPath, key);

			if (outputPath.empty()) {
				outputPath = BuildOutputPath(inputPath);
				Form->EditOutputPath->Text = String(outputPath.c_str());
			}

			if (Form->rbVigenere->Checked)
				EncryptVigenere(inputPath, outputPath, key);
			else if (Form->rbRSA->Checked)
				EncryptRsa(inputPath, outputPath);
			else
				throw std::runtime_error("Оберіть алгоритм шифрування!");

			TLogger::Write("*** ГОТОВО! ***");
		}
		catch (const std::exception& ex) {
			TLogger::Write("Помилка: " + String(ex.what()));
		}
	}
};

//---------------------------------------------------------------------------
__fastcall TForm2::TForm2(TComponent* Owner) : TForm(Owner) {}

//---------------------------------------------------------------------------
void __fastcall TForm2::BtnBrowseInputClick(TObject *Sender)
{
	TEncryptController(this).BrowseInput();
}

void __fastcall TForm2::BtnBrowseOutputClick(TObject *Sender)
{
	TEncryptController(this).BrowseOutput();
}

void __fastcall TForm2::BtnCryptClick(TObject *Sender)
{
	TEncryptController(this).Encrypt();
}

void __fastcall TForm2::iftxtClick(TObject *Sender)
{
	TLogger::Write("Тип: Текст (TXT)");
}

void __fastcall TForm2::ifjpgClick(TObject *Sender)
{
	TLogger::Write("Тип: Фото (JPG)");
}

void __fastcall TForm2::ifpngClick(TObject *Sender)
{
	TLogger::Write("Тип: Фото (PNG)");
}

void __fastcall TForm2::rsaClick(TObject *Sender)
{
	TLogger::Write("Алгоритм: RSA");
}

void __fastcall TForm2::vigenereClick(TObject *Sender)
{
	TLogger::Write("Алгоритм: Vigenere");
}

void __fastcall TForm2::Button8Click(TObject *Sender)
{
	MemoLog->Items->Clear();
}

void __fastcall TForm2::Button1Click(TObject *Sender)
{
	if (RsaKeys.d == 0 || RsaKeys.n == 0) {
		TLogger::Write("Спочатку зашифруйте файл — ключі ще не згенеровані!");
		return;
	}

	String dnStr = String((__int64)RsaKeys.d) + ":" + String((__int64)RsaKeys.n);
	Clipboard()->AsText = dnStr;

	TLogger::Write("Скопійовано в буфер: " + dnStr);
}
//---------------------------------------------------------------------------
