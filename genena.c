#include <Windows.h>
#include <string.h>
#include <stdlib.h>                      
#include <stdio.h>
#include <commdlg.h>

#include "resource.h"

//------------------------------------------------------------------------------------------
#define VERSION		"1.0"
#define APPLICATION_TITLE	"Genena - Generazione combinazioni SuperEnalotto v."VERSION

//------------------------------------------------------------------------------------------
// prototipi
//------------------------------------------------------------------------------------------
DWORD WINAPI CombinaThread(LPVOID pParam);
void combina(int starting, int k, int* out_str, int out_pos);
int FileExist(char *filename);

//------------------------------------------------------------------------------------------
// globali
//------------------------------------------------------------------------------------------
unsigned char gstopthread;
HANDLE hThread;
HWND ghDlg;			// handle del dialog
FILE *gfpout = NULL;
int gcnt;

//------------------------------------------------------------------------------------------
// RefreshCnt
//------------------------------------------------------------------------------------------
void RefreshCnt()
{
	char str[80];

	sprintf(str, "Combinazione %d", gcnt);
	SetDlgItemText(ghDlg, IDC_TEXTPROGRESS, str);
}

//------------------------------------------------------------------------------------------
// DlgProc
//------------------------------------------------------------------------------------------
BOOL CALLBACK DlgProc(HWND hDlg, UINT wMessage, WPARAM wParam, LPARAM lParam)
{
	int i;
	char str[80];

	switch (wMessage)
	{
		case WM_CREATE:
			return 0;

		case WM_DESTROY:
			break;

		case WM_CLOSE:
			break;

		case WM_TIMER:
			switch (wParam)
			{
				case 1:
					RefreshCnt();
					break;
			}
			break;

		case WM_INITDIALOG:
			ghDlg = hDlg;

			SetWindowText(hDlg, APPLICATION_TITLE);

			SendDlgItemMessage(hDlg, IDC_COMBOFROM, CB_ADDSTRING, 0, (long)"Tutte");
			for (i = 1; i <= 85; i++)
			{
				sprintf(str, "Primo numero %i", i);
				SendDlgItemMessage(hDlg, IDC_COMBOFROM, CB_ADDSTRING, 0, (long)str);
			}
			SendDlgItemMessage(hDlg, IDC_COMBOFROM, CB_SETCURSEL, 0/*index*/, 0);

			SetDlgItemText(hDlg, IDC_EDTOUTFILE, "C:\\PROVA\\GENERATO.TXT");
			SetDlgItemText(ghDlg, IDC_TEXTPROGRESS, "");

			hThread = NULL;
			break;

		case WM_PAINT:
			break;

		case WM_COMMAND:
			switch (LOWORD(wParam))
			{
				case IDC_BTNEXIT:
					EndDialog(hDlg, 1);
					break;

				case IDC_BTNRUN:
					if (hThread == NULL)								// if thread not running
					{
						DWORD ThreadID;

						gstopthread = FALSE;

						hThread = CreateThread(NULL, 0, (LPTHREAD_START_ROUTINE)CombinaThread, (LPVOID)NULL, 0, (LPDWORD)&ThreadID);
					}
					else												// if thread running
					{
						gstopthread = TRUE;
					}
					break;
			}
			break;

		default:
			return 0;
	}
	return 0;
}

//------------------------------------------------------------------------------------------
// WinMain
//------------------------------------------------------------------------------------------
int PASCAL WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int nCmdShow)
{
	DialogBox(hInstance, (const char *)IDD_MAINDLG, NULL, DlgProc);

	return TRUE;
}

//------------------------------------------------------------------------------------------
// CombinaThread
//------------------------------------------------------------------------------------------
DWORD WINAPI CombinaThread(LPVOID pParam)
{
	int comodo[6];

	int starting;
	int from;
	int to;
	int idx;
	int chk;
	int cancel;

	char outfilename[512];

	idx = SendDlgItemMessage(ghDlg, IDC_COMBOFROM, CB_GETCURSEL, 0, 0);
	chk = SendDlgItemMessage(ghDlg, IDC_CHKEND, BM_GETCHECK, 0, 0);
	if (idx == 0)	// se selezionato "tutti"
	{
		from = 1; 
		to = 85;
	}
	else
	{
		from = idx;
		to = idx;

		if (chk)	// se selezionato "fino alla fine"
			to = 85;
	}

	// disabilita bottoni
	EnableWindow(GetDlgItem(ghDlg, IDC_COMBOFROM), FALSE);
	EnableWindow(GetDlgItem(ghDlg, IDC_CHKEND), FALSE);
	EnableWindow(GetDlgItem(ghDlg, IDC_EDTOUTFILE), FALSE);
	EnableWindow(GetDlgItem(ghDlg, IDC_BTNEXIT), FALSE);

	// attiva pulsante "STOP" 
	SetDlgItemText(ghDlg, IDC_BTNRUN, "STOP");

	// permette aggiornamento video
	Sleep(1); 

	// legge nome file di output
	GetDlgItemText(ghDlg, IDC_EDTOUTFILE, outfilename, 512);

	// verifica se il file esiste già
	cancel = 0;
	if (FileExist(outfilename))
	{
		if (MessageBox(ghDlg, "Il file esiste già. Vuoi sovrascrivere", "Attenzione", MB_YESNO | MB_ICONASTERISK) != IDYES)
			cancel = 1;
	}

	if (!cancel)
	{
		// tenta di aprire il file
		gfpout = fopen(outfilename, "wt");
		if (gfpout == NULL)
		{
			MessageBox(ghDlg, "Impossibile creare il file", "Errore", MB_OK | MB_ICONERROR);
		}
		else
		{
			// inizializza conteggio combinazioni e attiva timer refresh
			gcnt = 0;
			SetTimer(ghDlg, 1, 500, NULL);

			// ciclo di generazione delle combinazioni
			for (starting = from; starting <= to; starting++)
			{
				comodo[0] = starting;
				combina(starting + 1, 5, comodo, 1);

				if (gstopthread)	// se richiesto stop usciamo dal ciclo
					break;
			}

			fclose(gfpout);

			// stoppiamo aggiornamento contatore e forza un refresh dei contatori 
			KillTimer(ghDlg, 1);
			RefreshCnt();
		}
	}

	// riabilita bottoni
	EnableWindow(GetDlgItem(ghDlg, IDC_COMBOFROM), TRUE);
	EnableWindow(GetDlgItem(ghDlg, IDC_CHKEND), TRUE);
	EnableWindow(GetDlgItem(ghDlg, IDC_EDTOUTFILE), TRUE);
	EnableWindow(GetDlgItem(ghDlg, IDC_BTNEXIT), TRUE);

	// ripristina pulsante "Esegui"
	SetDlgItemText(ghDlg, IDC_BTNRUN, "Esegui");

	hThread = NULL;
	return 0;
}

//------------------------------------------------------------------------------------------
// combina
//------------------------------------------------------------------------------------------
void combina(int starting, int k, int* out, int out_pos)
{
	int i;

	for (i = starting; i <= (90 - k + 1); i++)
	{
		out[out_pos] = i;
		if (k > 1)
		{
			combina(i + 1, (k - 1), out, (out_pos + 1));
		}
		else
		{
			gcnt++;
			fprintf(gfpout, "%i;%i;%i;%i;%i;%i\n", out[0], out[1], out[2], out[3], out[4], out[5]);
		}

		if (gstopthread)
			break;
	}
}

//------------------------------------------------------------------------------------------
// FileExist
//------------------------------------------------------------------------------------------
int FileExist(char *filename)
{
	FILE *fp;
	fp = fopen(filename, "rb");
	if (!fp)
		return FALSE;
	fclose(fp);
	return TRUE;
}
