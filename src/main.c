/*-----------------------------------------------------------------------------+
|                                                                              |
| filename: main.c                                                             |
| project:  ZX Spectrum Next - P(rint)W(orking)D(irectory)                     |
| author:   Stefan Zell                                                        |
| date:     10/18/2025                                                         |
|                                                                              |
+------------------------------------------------------------------------------+
|                                                                              |
| description:                                                                 |
|                                                                              |
| Application to print current working directory in ZX Spectrum Next           |
|                                                                              |
+------------------------------------------------------------------------------+
|                                                                              |
| Copyright (c) 10/18/2025 STZ Engineering                                     |
|                                                                              |
| This software is provided  "as is",  without warranty of any kind, express   |
| or implied. In no event shall STZ or its contributors be held liable for any |
| direct, indirect, incidental, special or consequential damages arising out   |
| of the use of or inability to use this software.                             |
|                                                                              |
| Permission is granted to anyone  to use this  software for any purpose,      |
| including commercial applications,  and to alter it and redistribute it      |
| freely, subject to the following restrictions:                               |
|                                                                              |
| 1. Redistributions of source code must retain the above copyright            |
|    notice, definition, disclaimer, and this list of conditions.              |
|                                                                              |
| 2. Redistributions in binary form must reproduce the above copyright         |
|    notice, definition, disclaimer, and this list of conditions in            |
|    documentation and/or other materials provided with the distribution.      |
|                                                                          ;-) |
+-----------------------------------------------------------------------------*/

/*============================================================================*/
/*                               Includes                                     */
/*============================================================================*/
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>

#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>

#include "libzxn.h"
#include "pwd.h"
#include "version.h"

/*============================================================================*/
/*                               Defines                                      */
/*============================================================================*/

/*============================================================================*/
/*                               Namespaces                                   */
/*============================================================================*/

/*============================================================================*/
/*                               Strukturen                                   */
/*============================================================================*/

/*============================================================================*/
/*                               Typ-Definitionen                             */
/*============================================================================*/

/*============================================================================*/
/*                               Konstanten                                   */
/*============================================================================*/

/*============================================================================*/
/*                               Variablen                                    */
/*============================================================================*/

/*!
In dieser Struktur werden alle globalen Daten der Anwendung gespeichert.
*/
static struct _state
{
  /*!
  If this flag is set, then this structure is initialized
  */
  bool bInitialized;

  /*!
  Action to execute (help, version, sreenshot, ...)
  */
  action_t eAction;

  /*!
  Backup: Current speed of Z80
  */
  uint8_t uiCpuSpeed;

  /*!
  If this flag is set, no messages are printed to the console (except error
  messages)
  */
  bool bQuiet;

  /*!
  If this variable is set to "true", the currenmt working directory is as a
  string variable exported to BASIC 
  */
  bool bSetVar;

  /*!
  Name of the BASIC variable ('a' - 'z')
  */
  char_t cVarName;

  /*!
  Buffer to hold the current working directory
  */
  char_t acPathName[ESX_PATHNAME_MAX];

  /*!
  Exitcode of the application, that is handovered to BASIC
  */
  int iExitCode;

} g_tState;

/*============================================================================*/
/*                               Prototypen                                   */
/*============================================================================*/

/*!
Diese Funktion wird einmalig beim Start der Anwendung zur Initialisierung aller
benoetigten Ressourcen aufgerufen.
*/
void _construct(void);

/*!
Diese Funktion wird einmalig beim Beenden der Anwendung zur Freigabe aller
belegten Ressourcen aufgerufen.
*/
void _destruct(void);

/*!
Diese Funktion interpretiert alle Argumente, die der Anwendung uebergeben
wurden.
*/
int parseArguments(int argc, char* argv[]);

/*!
Ausgabe der Hilfe dieser Anwendung.
*/
int showHelp(void);

/*!
Ausgabe der Versionsinformation dieser Anwendung.
*/
int showInfo(void);

/*!
This function prints the current working directory
*/
int printCwd(void);

/*!
Execute a BASIC command stored in "pCommand"
@param pCommand Pointer to buffer containing the command(s)
@return EOK = Success
*/
extern uint8_t execBasic(const uint8_t* pCommand) __z88dk_fastcall;

/*!
This function can be used to set a BASIC string variable to the given value
@param cVar Name of the variable to set
@param acValue Value to set
@return 0 = no error
*/
int setStrVariable(char_t cVar, char_t* acValue);

/*============================================================================*/
/*                               Klassen                                      */
/*============================================================================*/

/*============================================================================*/
/*                               Implementierung                              */
/*============================================================================*/

/*----------------------------------------------------------------------------*/
/* _construct()                                                               */
/*----------------------------------------------------------------------------*/
void _construct(void)
{
  g_tState.eAction       = ACTION_NONE;
  g_tState.iExitCode     = EOK;
  g_tState.acPathName[0] = '\0';
  g_tState.uiCpuSpeed    = zxn_getspeed();
  g_tState.bQuiet        = false;
  g_tState.bSetVar       = false;
  g_tState.cVarName      = '-';

  zxn_setspeed(RTM_28MHZ);
  g_tState.bInitialized  = true;
}


/*----------------------------------------------------------------------------*/
/* _destruct()                                                                */
/*----------------------------------------------------------------------------*/
void _destruct(void)
{
  if (g_tState.bInitialized)
  {
    zxn_setspeed(g_tState.uiCpuSpeed);
    g_tState.bInitialized  = false;
  }
}


/*----------------------------------------------------------------------------*/
/* main()                                                                     */
/*----------------------------------------------------------------------------*/
int main(int argc, char* argv[])
{
  _construct();
  atexit(_destruct);

  if (EOK == (g_tState.iExitCode = parseArguments(argc, argv)))
  {
    switch (g_tState.eAction)
    {
      case ACTION_NONE:
        g_tState.iExitCode = EOK;
        break;

      case ACTION_INFO:
        g_tState.iExitCode = showInfo();
        break;

      case ACTION_HELP:
        g_tState.iExitCode = showHelp();
        break;

      case ACTION_PRINT:
        g_tState.iExitCode = printCwd();
        break;
    }
  }

  return (int) (EOK == g_tState.iExitCode ? 0 : zxn_strerror(g_tState.iExitCode));
}


/*----------------------------------------------------------------------------*/
/* parseArguments()                                                           */
/*----------------------------------------------------------------------------*/
int parseArguments(int argc, char* argv[])
{
  int iReturn = EOK;

  g_tState.eAction = ACTION_NONE;

  int i = 1;

  while (i < argc)
  {
    const char* acArg = argv[i];

    if ('-' == acArg[0])
    {
      if ((0 == stricmp(acArg, "-h")) || (0 == stricmp(acArg, "--help")))
      {
        g_tState.eAction = ACTION_HELP;
      }
      else if ((0 == strcmp(acArg, "-v")) || (0 == stricmp(acArg, "--version")))
      {
        g_tState.eAction = ACTION_INFO;
      }
      else if ((0 == strcmp(acArg, "-q")) || (0 == stricmp(acArg, "--quiet")))
      {
        g_tState.bQuiet = true;
      }
      else if ((0 == strcmp(acArg, "-s")) || (0 == stricmp(acArg, "--set")))
      {
        if ((i + 1) < argc)
        {
          g_tState.bSetVar  = true;
          g_tState.cVarName = tolower(argv[++i][0]);

          if (!ZXN_BETWEEN(g_tState.cVarName, 'a', 'z'))
          {
            fprintf(stderr, "invalid variable name: '%c'\n", g_tState.cVarName);
            iReturn = EINVAL;
          }
        }
        else
        {
          fprintf(stderr, "option %s requires a value\n", acArg);
          iReturn = EINVAL;
          break;
        }  
      }
      else
      {
        fprintf(stderr, "unknown option: %s\n", acArg);
        iReturn = EINVAL;
        break;
      }
    }
    else
    {
      fprintf(stderr, "unexpected argument: %s\n", acArg);
      iReturn = EINVAL;
      break;
    }

    ++i;
  }

  if (ACTION_NONE == g_tState.eAction)
  {
    g_tState.eAction = ACTION_PRINT;
  }

  return iReturn;
}


/*----------------------------------------------------------------------------*/
/* showHelp()                                                                 */
/*----------------------------------------------------------------------------*/
int showHelp(void)
{
  char_t acAppName[0x10];
  strncpy(acAppName, VER_INTERNALNAME_STR, sizeof(acAppName));
  strupr(acAppName);

  /*      0.........1.........2.........3.      */
  printf("%s\n\n", VER_FILEDESCRIPTION_STR);
  printf("%s\n\n", "For anyone (like me) who keeps forgetting that \"CD\" " \
                   "does exactly the same thing ...");
  printf("%s [-q][-s name][-h|-v]\n\n", acAppName);
  printf(" -q[uiet]   no screen output\n");
  printf(" -s[et]     set variable 'name'\n");
  printf(" -h[elp]    print this help\n");
  printf(" -v[ersion] print version info\n");

  return EOK;
}


/*----------------------------------------------------------------------------*/
/* showInfo()                                                                 */
/*----------------------------------------------------------------------------*/
int showInfo(void)
{
  char_t acAppName[0x10];
  strncpy(acAppName, VER_INTERNALNAME_STR, sizeof(acAppName));
  strupr(acAppName);

  uint16_t uiOsVer = esx_m_dosversion();
  
  /*      0.........1.........2.........3.      */
  printf("%s " VER_LEGALCOPYRIGHT_STR "\n", acAppName);
  printf(" version " VER_FILEVERSION_STR " (NextOS %d.%02d)\n",
         zxn_bcd2bin(ESX_DOSVERSION_NEXTOS_MAJOR(uiOsVer)),
         zxn_bcd2bin(ESX_DOSVERSION_NEXTOS_MINOR(uiOsVer)));
  printf(" version " ZXN_VERSION_STR " (libzxn)\n");

#if 0 /* DOES NOT WORK ? */
 #if defined(__SDCC)
  #define SDCC_VERSION_STR ZXN_VER_STR(__SDCC_VERSION_MAJOR) "." \
                           ZXN_VER_STR(__SDCC_VERSION_MINOR) "." \
                           ZXN_VER_STR(__SDCC_VERSION_PATCH)
  printf(" version " SDCC_VERSION_STR " (SDCC)\n");
 #endif
#endif

  printf(" Stefan Zell (info@diezells.de)\n");

  return EOK;
}


/*----------------------------------------------------------------------------*/
/* printCwd()                                                                 */
/*----------------------------------------------------------------------------*/
int printCwd(void)
{
  int iReturn = EOK;

  if (0 == (iReturn = esx_f_getcwd(g_tState.acPathName)))
  {
    zxn_normalizepath(g_tState.acPathName);

    if (!g_tState.bQuiet)
    {
      fprintf(stdout, "%s\n", g_tState.acPathName);
    }

    if (g_tState.bSetVar)
    {
      if (ZXN_BETWEEN(g_tState.cVarName, 'a', 'z'))
      {
        int iResult = EOK;

        if (EOK != (iResult = setStrVariable(g_tState.cVarName, g_tState.acPathName)))
        {
          fprintf(stderr, "unable to set variable: 0x%02X\n", iResult);
          iReturn = ESTAT;
        }
      }
      else
      {
        fprintf(stderr, "invalid variable name: '%c'\n", g_tState.cVarName);
        iReturn = ERANGE;
      }
    }
  }
  else
  {
    fprintf(stderr, "reading cwd failed: %d\n", iReturn);
    iReturn = EBADF;
  }

  return iReturn;
}


/*----------------------------------------------------------------------------*/
/* setStrVariable()                                                           */
/*----------------------------------------------------------------------------*/
int setStrVariable(char_t cVar, char_t* acValue)
{
  int iResult = 0;

  /*
  Content of buffer {LET x$="value"}:

  uiBuffer[0] = 0xF1 ("LET")
  uiBuffer[1] = cVar
  uiBuffer[2] = '$'
  uiBuffer[3] = '='
  uiBuffer[4] = '\"'
  uiBuffer[5] = acValue
  uiBuffer[ ] = '\"'
  uiBuffer[ ] = '\r'
  uiBuffer[ ] = '\0'
  */

#if 1
  /*
  ACHTUNG:  Wenn mehr Speicher auf dem Stack allokiert wird, dann scheint es
            ein Problem mit dem Interpreter zu geben: Er meldet Fehler "4"
            ("out of memory") ...
  */

  // uint8_t uiBuffer[ESXDOS_PATH_MAX + 8];
  uint8_t uiBuffer[0x80 + 8];
  const uint16_t uiSIZE = sizeof(uiBuffer);

  DBGPRINTF("buffer = %p (0x%04X)\n", uiBuffer, uiSIZE);

  iResult = snprintf((char*) uiBuffer, uiSIZE, "%c%c$=\"%s\"\r",
                     0xF1, /* "LET" */
                     cVar,
                     acValue);

  if ((iResult < 0) || (iResult >= uiSIZE))
  {
    return ENOMEM;
  }

  return execBasic(uiBuffer);

#else
  /*
  ACHTUNG:  Wenn der Puffer auf dem Heap allokiert wird, dann stuerzt die
            Anwendung einfach ab ... und startet den Next neu ...
  */

  const uint16_t uiSIZE = ESXDOS_PATH_MAX + 8;

  uint8_t* uiBuffer = malloc(uiSIZE);

  DBGPRINTF("buffer = %p (0x%04X)\n", uiBuffer, uiSIZE);

  if (0 != uiBuffer)
  {
    iResult = snprintf((char*) uiBuffer, uiSIZE, "%c%c$=\"%s\"\r",
                       0xF1, /* "LET" */
                       cVar,
                       acValue);

    if ((iResult < 0) || (iResult >= uiSIZE))
    {
      iResult = EOVERFLOW;
    }
    else
    {
      iResult = execBasic(uiBuffer);
    }

    if (0 != uiBuffer)
    {
      free(uiBuffer);
      uiBuffer = 0;
    }
  }
  else
  {
    iResult = ENOMEM;
  }

  return iResult;
#endif
}


/*----------------------------------------------------------------------------*/
/*                                                                            */
/*----------------------------------------------------------------------------*/
