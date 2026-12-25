// unit246.c -- the memory card's messages for memcard_t.c, in the languages of tMemCard_Language: English twice (US and
// UK), French, German, Italian and Spanish. %d is the space that a file needs, in KB, and %s the game's name. The debug
// info has no name for this file

#include "common.h"

char tMemCardTable[_NUMBER_OF_MESSAGES][tMemCard_Language_Max][350] = {
    {    // _POSITIVE_RESPONSE__MID0
        "Yes",
        "Yes",
        "Oui",
        "Ja",
        "Sì",
        "Sí"
    },
    {    // _NEGATIVE_RESPONSE__MID1
        "No",
        "No",
        "Non",
        "Nein",
        "No",
        "No"
    },
    {    // _CONTINUE_RESPONSE__MID2
        "Continue",
        "Continue",
        "Continuer",
        "Fortfahren",
        "Continua",
        "Continuar"
    },
    {    // _NOT_ENOUGH_SPACE_REMAINING_ON_INSERTED_MEMORY_CARD__MID3
        "There is insufficient free space on the memory card (PS2). At least %dKB is needed to save this game's "
            "data. Do you wish to continue?",
        "There is insufficient free space on the memory card (PS2). At least %dKB is needed to save this game's "
            "data. Do you wish to continue?",
        "L'espace disponible sur la memory card (PS2) est insuffisant. %d Ko au minimum sont nécessaires pour "
            "sauvegarder les données de cette partie. Voulez-vous continuer ?",
        "Nicht genug Speicherplatz auf der Memory Card (PS2) vorhanden. Zum Speichern der Spieldaten werden "
            "mindestens %dKB benötigt. Fortfahren?",
        "Spazio non sufficiente sulla memory card (PS2). Sono necessari almeno %d KB per salvare i dati del "
            "gioco. Continuare?",
        "No hay suficiente espacio disponible en la memory card (PS2). Se necesitan al menos %dKB para guardar "
            "los datos del juego. ¿Quiere continuar?"
    },
    {    // _NO_MEMORY_CARD_DETECTED__MID4
        "Memory Card (PS2) is not inserted. At least %dKB is needed to save this game's data. Do you wish to "
            "continue?",
        "Memory Card (PS2) is not inserted. At least %dKB is needed to save this game's data. Do you wish to "
            "continue?",
        "Aucune memory card (PS2) n'est insérée. %d Ko au minimum sont nécessaires pour sauvegarder les données "
            "de cette partie. Voulez-vous continuer ?",
        "Keine Memory Card (PS2) eingelegt. Zum Speichern der Spieldaten werden mindestens %dKB benötigt. "
            "Fortfahren?",
        "La memory card (PS2) non è inserita. Sono necessari almeno %d KB per salvare i dati del gioco. "
            "Continuare?",
        "No se ha introducido la memory card (PS2). Se necesitan al menos  %dKB para guardar los datos del "
            "juego. ¿Quiere continuar?"
    },
    {    // _CHECKING_MEMORY_CARD_FOR_SPACE_AND_FORMAT_STATE__MID5
        "Checking memory card (PS2).",
        "Checking memory card (PS2).",
        "Vérification de la memory card (PS2) en cours.",
        "Überprüfe Memory Card (PS2).",
        "Controllo memory card (PS2) in corso.",
        "Comprobando memory card (PS2)."
    },
    {    // _ASK_USER_TO_INSERT_MEMORY_CARD__MID6
        "Please insert memory card (PS2).",
        "Please insert memory card (PS2).",
        "Veuillez insérer une memory card (PS2).",
        "Bitte legen Sie eine Memory Card (PS2) ein.",
        "Inserire una memory card (PS2)",
        "Introduzca la memory card (PS2)."
    },
    {    // _DETECTED_MEMORY_CARD_IS_NOT_FORMATTED__MID7
        "Memory Card (PS2) is not formatted. Do you wish to format the memory card (PS2)?",
        "Memory Card (PS2) is not formatted. Do you wish to format the memory card (PS2)?",
        "La memory card (PS2) n'est pas formatée. Voulez-vous la formater ?",
        "Memory Card (PS2) ist nicht formatiert. Memory Card (PS2) jetzt formatieren?",
        "La memory card (PS2) non è formattata. Formattare la memory card (PS2)?",
        "La memory card (PS2) no está formateada. ¿Quiere formatear la memory card (PS2)?"
    },
    {    // _USER_SELECTS_NOT_TO_FORMAT_MEMORY_CARD__MID8
        "Memory Card (PS2) will NOT be formatted. Do you wish to continue without saving?",
        "Memory Card (PS2) will NOT be formatted. Do you wish to continue without saving?",
        "La memory card (PS2) ne sera PAS formatée. Voulez-vous continuer sans sauvegarder ?",
        "Memory Card (PS2) wird NICHT formatiert. Fortfahren, ohne zu speichern?",
        "La memory card (PS2) NON verrà formattata. Continuare senza salvare?",
        "NO se formateará la memory card (PS2). ¿Quiere continuar sin guardar?"
    },
    {    // _ASK_USER_TO_CONFIRM_THEY_WISH_TO_FORMAT__MID9
        "Are you sure you want to format the inserted memory card (PS2)?",
        "Are you sure you want to format the inserted memory card (PS2)?",
        "Etes-vous sûr(e) de vouloir formater la memory card (PS2) qui est insérée ?",
        "Soll die eingelegte Memory Card (PS2) wirklich formatiert werden?",
        "Siete sicuri di voler formattare la memory card (PS2) inserita?",
        "¿Está seguro de que quiere formatear la memory card (PS2) introducida?"
    },
    {    // _PROCEEDING_WITH_FORMATTING_UNFORMATTED_MEMORY_CARD__MID10
        "Formatting. Please do not remove the memory card (PS2).",
        "Formatting. Please do not remove the memory card (PS2).",
        "Formatage en cours. Veuillez ne pas retirer la memory card (PS2).",
        "Formatierung. Bitte Memory Card (PS2) nicht entfernen.",
        "Formattazione in corso. Non rimuovere la memory card (PS2).",
        "Formateando. No extraer la memory card (PS2)."
    },
    {    // _FORMAT_OPERATION_COMPLETE__MID11
        "Format complete",
        "Format complete",
        "Formatage terminé ",
        "Formatierung abgeschlossen.",
        "Formattazione completata",
        "Formateado completado."
    },
    {    // _FORMAT_OPERATION_HAS_FAILED__MID12
        "Format failed. Try again or insert a new memory card (PS2).",
        "Format failed. Try again or insert a new memory card (PS2).",
        "Echec du formatage. Veuillez réessayer ou insérer une nouvelle memory card (PS2).",
        "Formatierung gescheitert. Nochmal versuchen oder eine neue Memory Card (PS2) einlegen.",
        "Errore durante la formattazione. Riprovare o inserire una nuova memory card (PS2).",
        "Fallo al formatear. Inténtelo de nuevo o introduzca otra memory card  (PS2)."
    },
    {    // _DETECTED_A_PLAYSTATION_MEMORY_CARD__MID13
        "This title is not compatible with the memory card. Do you wish to continue without saving?",
        "This title is not compatible with the memory card. Do you wish to continue without saving?",
        "Ce titre n'est pas compatible avec la memory card. Voulez-vous continuer sans sauvegarder ?",
        "Dieser Titel ist nicht mit der Memory Card kompatibel. Fortfahren, ohne zu speichern?",
        "Il prodotto non è compatibile con la memory card. Continuare senza salvare?",
        "Este juego no es compatible con la memory card. ¿Quiere continuar sin guardar?"
    },
    {    // _DETECTED_A_POCKET_STATION__MID14
        "This title is not compatible with the PocketStation. Do you wish to continue without saving?",
        "This title is not compatible with the PocketStation. Do you wish to continue without saving?",
        "Ce titre n'est pas compatible avec la PocketStation. Désirez-vous continuer sans sauvegarder ?",
        "Dieser Titel ist nicht mit der PocketStation kompatibel. Fortfahren, ohne zu speichern?",
        "Il prodotto non è compatibile con la PocketStation. Continuare senza salvare?",
        "Este juego no es compatible con PocketStation. ¿Quiere continuar sin guardar?"
    },
    {    // _WRITE_OPERATION_IS_PROCEEDING_PLAYER_IS_INSTRUCTED_NOT__MID15
        "Saving file. Please do not remove the memory card (PS2).",
        "Saving file. Please do not remove the memory card (PS2).",
        "Sauvegarde du fichier en cours. Veuillez ne pas retirer la memory card (PS2).",
        "Datei wird gespeichert. Bitte Memory Card (PS2) nicht entfernen.",
        "Salvataggio dati. Non rimuovere la memory card (PS2).",
        "Guardando archivo. No extraer la memory card (PS2)."
    },
    {    // _WRITE_OPERATION_HAS_COMPLETED_SUCCESSFULLY__MID16
        "Save complete",
        "Save complete",
        "Sauvegarde terminée. ",
        "Speichern abgeschlossen.",
        "Salvataggio completato",
        "Operación completada."
    },
    {    // _WRITE_OPERATION_HAS_FAILED__MID17
        "Save failed. Try again or insert a new memory card (PS2).",
        "Save failed. Try again or insert a new memory card (PS2).",
        "Echec de la sauvegarde. Veuillez réessayer ou insérer une nouvelle memory card (PS2).  ",
        "Speichern gescheitert. Erneut versuchen oder eine neue Memory Card (PS2) einlegen.",
        "Salvataggio fallito. Riprovare o inserire una nuova memory card (PS2).",
        "Error al guadar. Inténtelo de nuevo o introduzca otra memory card (PS2)."
    },
    {    // _LOAD_OPERATION_IS_PROCEEDING_USER_IS_INSTRUCTED_NOT__MID18
        "Loading. Please do not remove the memory card (PS2).",
        "Loading. Please do not remove the memory card (PS2).",
        "Chargement en cours. Veuillez ne pas retirer la memory card (PS2).",
        "Ladevorgang. Bitte Memory Card (PS2) nicht entfernen.",
        "Caricamento dei dati in corso. Non rimuovere la memory card (PS2).",
        "Cargando. No extraer la memory card (PS2)."
    },
    {    // _DETECTED_MEMORY_CARD_DOES_NOT_CONTAIN_A_SAVED__MID19
        "%s saved game does not exist on the memory card (PS2).",
        "%s saved game does not exist on the memory card (PS2).",
        "Il n'existe pas de partie sauvegardée de %s sur cette memory card (PS2).",
        "Das gespeicherte Spiel %s ist nicht auf Memory Card (PS2) vorhanden.",
        "Non esiste alcuna partita salvata di %s nella memory card (PS2).",
        "No hay datos guardados de %s en la memory card (PS2)."
    },
    {    // _LOAD_OPERATION_HAS_COMPLETED_SUCCESSFULLY__MID20
        "Load complete",
        "Load complete",
        "Chargement terminé",
        "Ladevorgang abgeschlossen.",
        "Caricamento completato",
        "Carga completada."
    },
    {    // _LOAD_OPERATION_HAS_FAILED__MID21
        "Load failed. Try again or insert a new memory card (PS2).",
        "Load failed. Try again or insert a new memory card (PS2).",
        "Echec du chargement. Veuillez réessayer ou insérer une nouvelle memory card (PS2).",
        "Ladevorgang gescheitert. Erneut versuchen oder eine neue Memory Card (PS2) einlegen.",
        "Caricamento fallito. Riprovare o inserire una nuova memory card (PS2).",
        "Fallo al cargar. Inténtelo de nuevo o introduzca otra memory card (PS2)."
    },
    {    // _LOAD_FAILED_DUE_TO_UNFORMATTED_MEMORY_CARD__MID22
        "Load failed. Memory Card (PS2) is not formatted.",
        "Load failed. Memory Card (PS2) is not formatted.",
        "Le chargement a échoué. La memory card (PS2) n'est pas formatée.",
        "Ladevorgang gescheitert. Die Memory Card (PS2) ist nicht formatiert.",
        "Errore durante il caricamento. La memory card (PS2) non è formattata.",
        "Fallo al cargar. La memory card (PS2) no está formateada."
    },
    {    // _LOAD_FAILED_DUE_TO_NO_MEMORY_CARD__MID23
        "Load failed. Memory Card (PS2) is not inserted.",
        "Load failed. Memory Card (PS2) is not inserted.",
        "Le chargement a échoué. Aucune memory card (PS2) n'est insérée.",
        "Ladevorgang gescheitert. Keine Memory Card (PS2) eingelegt.",
        "Errore durante il caricamento. La memory card (PS2) non è inserita.",
        "Fallo al cargar. No se ha introducido la memory card (PS2)."
    },
    {    // _SAVE_OPERATION_FAILED__MID24
        "Save failed.",
        "Save failed.",
        "Echec de la sauvegarde.",
        "Speichervorgang gescheitert.",
        "Errore durante il salvataggio",
        "Fallo al guardar."
    },
    {    // _SAVE_OPERATION_HAS_FAILED_ASK_USER_TO_RETRY__MID25
        "Save failed. Do you wish to retry?",
        "Save failed. Do you wish to retry?",
        "La sauvegarde a échoué. Souhaitez-vous réessayer ?",
        "Speichervorgang gescheitert. Möchten Sie es noch einmal versuchen?",
        "Errore durante il salvataggio. Desiderate riprovare?",
        "Fallo al guardar. ¿Reintentar?"
    },
    {    // _SAVE_FAILED_DUE_TO_UNFORMATTED_MEMORY_CARD__MID26
        "Save failed. Memory Card (PS2) is not formatted.",
        "Save failed. Memory Card (PS2) is not formatted.",
        "La sauvegarde a échoué. La memory card (PS2) n'est pas formatée.",
        "Speichervorgang gescheitert. Die Memory Card (PS2) ist nicht formatiert.",
        "Errore durante il salvataggio. La memory card (PS2) non è formattata.",
        "Fallo al guardar. La memory card (PS2) no está formateada."
    },
    {    // _SAVE_FAILED_DUE_TO_NO_MEMORY_CARD__MID27
        "Save failed. Memory Card (PS2) is not inserted. At least %dKB is needed to save this game's data. Do "
            "you wish to continue without saving?",
        "Save failed. Memory Card (PS2) is not inserted. At least %dKB is needed to save this game's data. Do "
            "you wish to continue without saving?",
        "La sauvegarde a échoué. Aucune memory card (PS2) n'est insérée. %d Ko au minimum sont nécessaires pour "
            "sauvegarder les données de cette partie. Voulez-vous continuer sans sauvegarder ?",
        "Speichervorgang gescheitert. Keine Memory Card (PS2) eingelegt. Zum Speichern der Spieldaten werden "
            "mindestens %dKB benötigt. Fortfahren, ohne zu speichern?",
        "Errore durante il salvataggio. La memory card (PS2) non è inserita. Sono necessari almeno %d KB per "
            "salvare i dati del gioco. Continuare senza salvare?",
        "Fallo al guardar. No se ha introducido la memory card (PS2). Se necesitan al menos  %dKB para guardar "
            "los datos del juego. ¿Quiere continuar sin guardar la partida?"
    },
    {    // _SAVE_FAILED_DUE_TO_NO_SPACE__MID28
        "Save failed. There is insufficient free space on the memory card (PS2).  At least  %dKB is needed to "
            "save this game's data.  Do you wish to continue without saving?",
        "Save failed. There is insufficient free space on the memory card (PS2).  At least  %dKB is needed to "
            "save this game's data.  Do you wish to continue without saving?",
        "La sauvegarde a échoué. L'espace disponible sur la memory card (PS2) est insuffisant. %d Ko au minimum "
            "sont nécessaires pour sauvegarder les données de cette partie. Voulez-vous continuer sans sauvegarder ?",
        "Speichervorgang gescheitert. Nicht genug Speicherplatz auf der Memory Card (PS2) vorhanden. Zum "
            "Speichern der Spieldaten werden mindestens %dKB benötigt. Fortfahren, ohne zu speichern?",
        "Errore durante il salvataggio. Spazio non sufficiente sulla memory card (PS2). Sono necessari almeno %d "
            "KB per salvare i dati del gioco. Continuare senza salvare?",
        "Fallo al guardar. No hay suficiente espacio disponible en la memory card (PS2). Se necesitan al menos "
            "%dKB para guardar los datos del juego. ¿Quiere continuar sin guardar la partida?"
    },
    {    // _START_UNFORMATTED_MEMORY_CARD__MID29
        "Memory Card (PS2) is not formatted. At least %dKB is needed to save this game's data. Do you wish to "
            "continue?",
        "Memory Card (PS2) is not formatted. At least %dKB is needed to save this game's data. Do you wish to "
            "continue?",
        "La memory card (PS2) n'est pas formatée. %d Ko au minimum sont nécessaires pour sauvegarder les données "
            "de cette partie. Voulez-vous continuer ?",
        "Die Memory Card (PS2) ist nicht formatiert. Zum Speichern der Spieldaten werden mindestens %dKB "
            "benötigt. Fortfahren?",
        "La memory card (PS2) non è formattata. Sono necessari almeno %d KB per salvare i dati del gioco. "
            "Continuare?",
        "La memory card (PS2) no está formateada. Se necesitan al menos  %dKB para guardar los datos del juego. "
            "¿Quiere continuar?"
    }
};
