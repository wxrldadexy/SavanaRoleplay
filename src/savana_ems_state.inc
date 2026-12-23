// EMS-only runtime state; never persisted into civilian inventory or character skin.
#define EMS_EQUIPMENT (7)
#define EMS_STRETCHER_SLOT (7)
#define EMS_DIALOG (4983)
#define EMS_EXAM_CAUSE (250)
new const gEmsEquipmentMax[EMS_EQUIPMENT]={10,5,5,4,2,1,1};
new const gEmsEquipmentName[EMS_EQUIPMENT][]={"Bandaj","Tibbi canta","Turnike","Atel","Oksijen","Defibrilator","Sedye"};
new const gEmsFleetModel[5]={416,599,490,426,487};
new const gEmsFleetRank[5]={2,3,5,6,7};
new const gEmsFleetName[5][]={"Ambulance","Ranger","FBI Rancher","Premier","Maverick"};
new const gEmsTreatmentTime[6]={10,15,30,40,60,120};
new const gEmsTreatmentPrice[6]={100,150,250,350,500,750};
new const gEmsTreatmentName[6][]={"Muayene","Hafif tedavi","Orta tedavi","Kirik tedavisi","Agir tedavi","Ameliyat"};
new gEmsSalary[10],gEmsSession[MAX_PLAYERS],gEmsSeconds[MAX_PLAYERS],gEmsRate[MAX_PLAYERS],gEmsSavedSeconds[MAX_PLAYERS],gEmsSavedCases[MAX_PLAYERS];
new gEmsSpecialty[MAX_PLAYERS],gEmsAssignment[MAX_PLAYERS],gEmsWarnings[MAX_PLAYERS];
new gEmsKit[MAX_PLAYERS][EMS_EQUIPMENT],gEmsStock[MAX_VEHICLES+1][EMS_EQUIPMENT];
new bool:gEmsUniform[MAX_PLAYERS],bool:gEmsStretcher[MAX_PLAYERS],bool:gEmsSiren[MAX_VEHICLES+1];
new gEmsLampObject[MAX_VEHICLES+1];
new gEmsInterventions[MAX_PLAYERS],gEmsOfferMedic[MAX_PLAYERS],gEmsOfferGen[MAX_PLAYERS],gEmsOfferType[MAX_PLAYERS],gEmsOfferUntil[MAX_PLAYERS];
new gEmsTransportMedic[MAX_PLAYERS],gEmsTransportGen[MAX_PLAYERS],gEmsTransportVehicle[MAX_PLAYERS];
new bool:gEmsReady;
