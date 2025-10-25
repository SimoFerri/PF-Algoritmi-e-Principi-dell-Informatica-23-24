#include<stdio.h>
#include<stdlib.h>
#include<string.h>

#define DIM 256
#define HASH_TABLE_DIM 1024
#define HASH_MULT_COST 0.086

/*************************** Definizione dei Tipi ***************************/
// LOTTI (magazzino)
typedef struct batch_ {
	unsigned int quantity, expire;
	struct batch_ *next;
} batch_t;

// SCAFFALI (magazzino)
typedef struct shelf_ {
	char *name;
	batch_t *batch;
	unsigned int total;
	struct shelf_ *next;
} shelf_t;

// INGREDIENTI
typedef struct ingredient_ {
	shelf_t *shelf;
	unsigned int quantity;
	struct ingredient_ *next;
} ingredient_t;

// RICETTE
typedef struct recipe_ {
	char *name;
	unsigned int pendingOrders;
	unsigned int weight;
	ingredient_t *ingredients;
	struct recipe_ *next;
} recipe_t;

// ORDINI
typedef struct order_ {
	recipe_t *recipe;
	unsigned int quantity, time, weight;
	struct order_ *next;
} order_t;

// Liste di ordini
typedef struct orderList_ {
	order_t *head, *tail;
} orderList_t;

/**************************** Prototitpi Funzioni *********************************/
int hashFunction(char *name);
void add_recipe(recipe_t **recipes, shelf_t **warehouse);		// Aggiunge al ricettario (tabella hash) una ricetta.
void remove_recipe(recipe_t **recipes);					// Rimuove, se presente nel ricettario, una ricetta.
void new_order(unsigned int time, recipe_t **recipes, shelf_t **warehouse, orderList_t *ordersReady, orderList_t *ordersQueue); // Riceve un nuovo ordine e decide se prepararlo o metterlo in attesa.
void check_orders(unsigned int time, shelf_t **warehouse, orderList_t *ordersReady, orderList_t *ordersQueue);	// Verifica se dopo un rifornimento è possibile evadere degli ordini in attesa e in caso lo fa.
void supply(shelf_t **warehouse, char *command);			// Riceve un rifornimento e aggiorna il magazzino (tabella hash).
void deliver(orderList_t *ordersReady, unsigned int loadWeight);	// Stampa la lista degli ordini da caricare nel camion.

// INGREDIENTI
ingredient_t* create_ingredient_node(char *name, unsigned int quantity, shelf_t **warehouse);	// Crea il nodo rappresentante un ingrediente.

// RICETTE
recipe_t* create_recipe_node(recipe_t **recipes, shelf_t **warehouse);		// Crea il nodo rappresentante una ricetta.
void destroy_recipe_node(recipe_t *recipe);					// Distrugge il nodo rappresentante una ricetta.
recipe_t* search_recipe(char *name, recipe_t **recipes);			// Cerca una ricetta basandosi sul nome.
void free_recipes_table(recipe_t **recipes);					// Libera tutta la memoria occupata dal ricettario.

// MAGAZZINO
shelf_t* search_shelf(shelf_t **warehouse, char *name);			// Cerca uno scaffale basandosi sul nome.
void update_warehouse(shelf_t **warehouse, recipe_t *recipe, unsigned int orderQuantity); // Aggiorna gli scaffali del magazzino.
void destroy_shelf_node(shelf_t *shelf);				// Distrugge il nodo rappresentante uno scaffale.
void free_warehouse_table(shelf_t **warehouse);				// Libera tutta la memoria occupata dal magazzino.

// ORDINI
int is_order_satisfable(unsigned int time, shelf_t **warehouse, recipe_t *recipe, unsigned int orderQuantity);	// Verifica se un ordine è soddisfacibile o meno con le attuali risorse presenti in magazzino.
void add_order_first(orderList_t *list, order_t *order);		// Aggiunge un ordine in testa alla lista.
void add_order_last(orderList_t *list, order_t *order);			// Aggiunge un ordine in fondo alla lista.
void add_order_ord(orderList_t *list, order_t *order, char type);	// Aggiunge un ordine in modo ordinato ("t" tempo, "w" peso).
order_t* get_first_order(orderList_t *list);				// Restituisce il primo ordine della lista.
void free_order_list(orderList_t *list);				// Libera tutta la memoria occupata dalle liste di ordini.

/********************************* MAIN *************************************/
int main() {
	int i, res;
	
	recipe_t *recipes[HASH_TABLE_DIM];
	shelf_t *warehouse[HASH_TABLE_DIM];
	orderList_t *ordersReady, *ordersQueue;
	char command[DIM];
	unsigned int time, loadWeight, loadTime;

	for(i = 0; i < HASH_TABLE_DIM; i++) {				// Inizializza tutte le celle delle hash table a NULL, tabelle
		recipes[i] = NULL;					// vuote.
		warehouse[i] = NULL;
	}
	ordersReady = malloc(sizeof(orderList_t));			// Inizializza le liste di ordini pronti e ordini in attesa.
	ordersQueue = malloc(sizeof(orderList_t));
	ordersReady->head = ordersReady->tail = ordersQueue->head = ordersQueue->tail = NULL;

	time = 0;
	res = scanf("%u %u %s", &loadTime, &loadWeight, command);	// Legge i valori iniziali e il primo comando.
	while(res > 0) {
		if(time != 0 && time % loadTime == 0) {			// Se il tempo combacia con il tempo di consegna allora consegna.
			deliver(ordersReady, loadWeight);
		}
		if(!strcmp(command, "aggiungi_ricetta")) {		// Comando di aggiunta di una ricetta.
			add_recipe(recipes, warehouse);
			res = scanf("%s", command);
		} else if(!strcmp(command, "rimuovi_ricetta")) {	// Comando di rimozione di una ricetta.
			remove_recipe(recipes);
			res = scanf("%s", command);
		} else if(!strcmp(command, "ordine")) {			// Comando di ricezione di un ordine
			new_order(time, recipes, warehouse, ordersReady, ordersQueue);
			res = scanf("%s", command);
		} else if(!strcmp(command, "rifornimento")) {		// Comando di ricezione di un rifornimento.
			supply(warehouse, command);
			check_orders(time, warehouse, ordersReady, ordersQueue);
		}

		time++;							// Incremento del tempo e lettura del comando successivo.
	}
	
	if(time != 0 && time % loadTime == 0) {				// Se dopo l'ultimo comando il tempo combacia con il tempo di
		deliver(ordersReady, loadWeight);			// consegna allora consegna.
	}

	free_recipes_table(recipes);					// Elimina le ricette rimaste nel ricettario.
	free_warehouse_table(warehouse);				// Elimina tutti gli scaffali rimasti nel magazzino.
	free_order_list(ordersReady);					// Elimina tutti gli ordini rimasti nella lista di ordini pronti.
	free_order_list(ordersQueue);					// Elimina tutti gli ordini rimasti nella lista di ordini in attesa.

	return 0;
}

/*************************** Sviluppi delle Funzioni ******************************/
int hashFunction(char *name) {
	float x;
	unsigned int a, b;
	int i;

	for(i = 0, a = 0; name[i] != '\0'; i++) {
		a += name[i];
	}

	x = a * HASH_MULT_COST;
	b = (unsigned int)x;
	x -= b;
	
	return x * HASH_TABLE_DIM;
}

/******************** INGREDIENTI ************************/
ingredient_t* create_ingredient_node(char *name, unsigned int quantity, shelf_t **warehouse) {
	ingredient_t *ingr;
	int index;

	ingr = malloc(sizeof(ingredient_t));		// Alloca lo spazio necessario all'ingrediente e ne inizializza i valori.
	ingr->quantity = quantity;
	ingr->shelf = search_shelf(warehouse, name);
	if(!ingr->shelf) {
		ingr->shelf = malloc(sizeof(shelf_t));
		ingr->shelf->name = name;
		ingr->shelf->total = 0;
		ingr->shelf->batch = NULL;
		index = hashFunction(name);
		ingr->shelf->next = warehouse[index];
		warehouse[index] = ingr->shelf;
	} else {
		free(name);
	}
	ingr->next = NULL;

	return ingr;
}

/************************* RICETTE **************************/
recipe_t* create_recipe_node(recipe_t **recipes, shelf_t **warehouse) {
	char *str, *recipeName, *ingrName, car;
	int res, len;
	unsigned int quantity;
	ingredient_t *ingr;
	recipe_t *recipe = NULL;

	str = malloc(sizeof(char) * DIM);
	res = scanf("%s", str);				// Legge il nome della nuova ricetta.
	len = strlen(str);				// Ottimizza lo spazio allocando solo la memoria strettamente necessaria.
	recipeName = malloc(sizeof(char) * (len + 1));
	strcpy(recipeName, str);
	free(str);

	if(res > 0 && !search_recipe(recipeName, recipes)) {		// Se la ricetta non è presente nel ricettario la aggiunge.
		recipe = malloc(sizeof(recipe_t));			// Alloca lo spazio per la ricetta e inizializza i valori.
		recipe->name = recipeName;
		recipe->pendingOrders = 0;
		recipe->weight = 0;
		recipe->ingredients = NULL;
		recipe->next = NULL;

		str = malloc(sizeof(char) * DIM);			// e li aggiunge alla lista degli ingredienti della ricetta.
		res = scanf("%c", &car);
		while(res > 0 && car != '\n') {
			res = scanf("%s %u", str, &quantity);
			len = strlen(str);
			ingrName = malloc(sizeof(char) * (len + 1));	// Ottimizza come poco sopra lo spazio.
			strcpy(ingrName, str);
			recipe->weight += quantity;					// Aggiorna il peso del prodotto.
			ingr = create_ingredient_node(ingrName, quantity, warehouse);	// Crea il nodo dell'ingrediente.
			ingr->next = recipe->ingredients;				// Inserisce l'ingrediente nella lista.
			recipe->ingredients = ingr;

			res = scanf("%c", &car);
		}
		free(str);						// Dealloca lo spazio che non è stato utilizzato.
	} else {					// Altrimenti ignora il comando.
		free(recipeName);					// Libera lo spazio allocato per il nome della ricetta
		res = scanf("%c", &car);				// Legge senza fare nient'altro la lista degli ingredienti per
		while(car != '\n') {					// liberare lo standard input.
			res = scanf("%c", &car);
		}	
	}

	return recipe;
}

void destroy_recipe_node(recipe_t *recipe) {
	ingredient_t *ingrCurr, *tmp;

	ingrCurr = recipe->ingredients;			// Distrugge tutti i nodi nella lista degli ingredienti.
	while(ingrCurr) {
		tmp = ingrCurr;
		ingrCurr = ingrCurr->next;
		free(tmp);
	}
	free(recipe->name);				// Dealloca lo spazio occupato dalla ricetta.
	free(recipe);
}

recipe_t* search_recipe(char *name, recipe_t **recipes) {
	int index;
	recipe_t *tmp;

	index = hashFunction(name);			// Trova l'indice corrispondete alla ricetta nel ricettario.
	tmp = recipes[index];
	while(tmp && strcmp(name, tmp->name) != 0) {	// Fino a che il nome della ricetta corrente non è lo stesso della ricetta cercata
		tmp = tmp->next;			// scorre la lista di ricette a quell'indice, se la ricetta corrente raggiunge.
	}						// NULL allora la ricetta non è presente nel ricettario.

	return tmp;
}

void add_recipe(recipe_t **recipes, shelf_t **warehouse) {
	recipe_t *recipe;
	int index;

	recipe = create_recipe_node(recipes, warehouse);	// Crea il nodo rappresentate la ricetta.
	if(recipe) {						// Se la ricetta è stata effettivamente creata la aggiunge.
		index = hashFunction(recipe->name);			// Trova l'indice corrispondente alla ricetta nel ricettario.
		recipe->next = recipes[index];				// Aggiunge la ricetta in testa alla lista di ricette
		recipes[index] = recipe;				// corrispondenti a quell'indice.
		printf("aggiunta\n");
	} else {						// Altrimenti ingora il comando.
		printf("ignorato\n");
	}
}

void remove_recipe(recipe_t **recipes) {
	recipe_t *curr, *prec;
	char name[DIM];
	int index, res;

	res = scanf("%s", name);			// Legge il nome della ricetta da rimuovere.
	if(res > 0) {
		index = hashFunction(name);			// Trova l'indice corrispondente alla ricetta nel ricettario.
		prec = NULL;
		curr = recipes[index];
		while(curr && strcmp(name, curr->name) != 0) {	// Scorre la lista di ricette corrispondenti a quell'indice fino a che
			prec = curr;				// il nome della ricetta corrente e quello della ricetta da rimuovere
			curr = curr->next;			// non coincidono.
		}

		if(curr && curr->pendingOrders == 0) {		// Se la ricetta da rimuovere esiste allora la rimuove e non ci sono ordini
			if(!prec) {				// pendenti allora la rimuove.
				recipes[index] = curr->next;
			} else {
				prec->next = curr->next;
			}
			destroy_recipe_node(curr);		// Libera lo spazio allocato per la memorizzazione della ricetta.
			printf("rimossa\n");
		} else if(curr) {				// Se esiste allora vuol dire che ci sono ordini pendenti.
			printf("ordini in sospeso\n");
		} else {					// Altrimenti ignora il comando.
			printf("non presente\n");
		}
	}
}


void free_recipes_table(recipe_t **recipes) {
	int i;
	recipe_t *curr, *tmp;

	for(i = 0; i < HASH_TABLE_DIM; i++) {
		curr = recipes[i];
		while(curr) {
			tmp = curr;
			curr = curr->next;
			destroy_recipe_node(tmp);
		}
		recipes[i] = NULL;
	}
}

/******************************* MAGAZZINO *******************************/
void supply(shelf_t **warehouse, char *command) {
	shelf_t *shelf, *shelfCurr;
	batch_t *batch, *curr, *prec;
	char *str, *ingrName;
	int len, res, index, stop;
	unsigned int quantity, expire;
	
	str = malloc(sizeof(char) * DIM);
	res = scanf("%s", str);
	stop = !strcmp(str, "aggiungi_ricetta") || !strcmp(str, "rimuovi_ricetta") || !strcmp(str, "ordine") || !strcmp(str, "rifornimento");
	while(res > 0 && !stop) {
		res = scanf("%u %u", &quantity, &expire);
		batch = malloc(sizeof(batch_t));					// Crea il lotto.
		batch->quantity = quantity;
		batch->expire = expire;
		shelfCurr = search_shelf(warehouse, str);
		if(!shelfCurr) { 				// Se non esiste lo scaffale per quell'ingrediente lo crea.
			len = strlen(str);
			ingrName = malloc(sizeof(char) * (len + 1));	// Ottimizza lo spazio allocando solo la memoria strettamente necessaria.
			strcpy(ingrName, str);
			shelf = malloc(sizeof(shelf_t));		// Alloca lo spazio per lo scaffale.
			shelf->name = ingrName;
			shelf->batch = batch;				// Inserisce l'ingrediente nello scaffale	
			shelf->total = batch->quantity;
			index = hashFunction(ingrName);			// Trova l'indice corrisp allo scaffale nel magazzino.
			shelf->next = warehouse[index];			// Inserisce lo scaffale nel magazzino.
			warehouse[index] = shelf;		
		} else {					// Altrimenti aggiunge semplicemente a quello esistente.
			shelfCurr->total += batch->quantity;
			prec = NULL;
			curr = shelfCurr->batch;			// Scorre la lista di lotti sullo scaffale fino a che
			while(curr && curr->expire < batch->expire) {	// la data di scadenza del lotto corrente non supera
				prec = curr;				// quella del lotto da aggiungere, a quel punto inserisce
				curr = curr->next;			// il lotto appena prima di quello corrente.
			}
			if(curr && curr->expire == batch->expire) {
				curr->quantity += batch->quantity;
				free(batch);
			} else {
				batch->next = curr;
				if(!prec) {					// Se prec == NULL allora curr è il primo lotto, pertanto
					shelfCurr->batch = batch;		// bisogna cambiare il riferimento alla testa della lista.
				} else {					// Altrimenti curr è un lotto intermedio o l'ultimo
					prec->next = batch;			// quindi basta cambiare il riferimento del nodo prec.
				}
			}
		}
		res = scanf("%s", str);
		stop = !strcmp(str, "aggiungi_ricetta") || !strcmp(str, "rimuovi_ricetta") || !strcmp(str, "ordine") || !strcmp(str, "rifornimento");
	}
	strcpy(command, str);
	free(str);						// Dealloca lo spazio che non è stato utilizzato.
	
	printf("rifornito\n");
}

void update_warehouse(shelf_t **warehouse, recipe_t *recipe, unsigned int orderQuantity) {
	ingredient_t *ingrRecCurr;
	batch_t *batchCurr;
	shelf_t *shelfCurr;
	unsigned int ingrRecCurrQuant;

	ingrRecCurr = recipe->ingredients;				// Scorre la lista di ingredienti necessari alla preparazione
	while(ingrRecCurr) {						// della ricetta.
		ingrRecCurrQuant = ingrRecCurr->quantity * orderQuantity;
		shelfCurr = ingrRecCurr->shelf;
		batchCurr = shelfCurr->batch;				// Scorre la lista dei lotti presenti nello scaffale.
		while(batchCurr && ingrRecCurrQuant > 0) {
			if(ingrRecCurrQuant >= batchCurr->quantity) {		// Sottrae la quantità del lotto dalla
				ingrRecCurrQuant -= batchCurr->quantity;	// quantità necessaria alla preparazione.
				shelfCurr->total -= batchCurr->quantity;
				shelfCurr->batch = batchCurr->next;		// Se gli ingredienti necessari sono maggiori di quelli
				free(batchCurr);				// del lotto sicuramente il lotto è il primo dello
				batchCurr = shelfCurr->batch;			// scaffale quindi va cambiato il riferimento della testa
			} else {						// Se gli ingredienti necessari sono meno di quelli del
				batchCurr->quantity -= ingrRecCurrQuant;	// lotto allora li sottrae alla quantità del lotto e
				shelfCurr->total -= ingrRecCurrQuant;
				ingrRecCurrQuant = 0;				// pone gli ingredienti necessari a zero
			}
		}
		ingrRecCurr = ingrRecCurr->next;			// Passa all'ingrediente successivo nella lista della ricetta.
	}
}

shelf_t* search_shelf(shelf_t **warehouse, char *name) {
	int index;
	shelf_t *curr;

	index = hashFunction(name);				// Trova l'indice corrispondente allo scaffale nel magazzino.
	curr = warehouse[index];				// Scorre tutti gli scaffali corrispondenti a quell'indice
	while(curr && strcmp(name, curr->name) != 0) {		// fino a che il nome dello scaffale corrispondente non coincide
		curr = curr->next;				// con quello cercato, se arriva a NULL allora lo scaffale non c'è.
	}

	return curr;
}

void destroy_shelf_node(shelf_t *shelf) {
	batch_t *curr, *tmp;

	curr = shelf->batch;					// Scorre tutta la lista di lotti dello scaffale e distrugge
	while(curr) {						// ogni nodo.
		tmp = curr;
		curr = curr->next;
		free(tmp);
	}
	free(shelf->name);					// Libera lo spazio allocato dallo scaffale.
	free(shelf);
}

void free_warehouse_table(shelf_t **warehouse) {
	int i;
	shelf_t *curr, *tmp;

	for(i = 0; i < HASH_TABLE_DIM; i++) {
		curr = warehouse[i];
		while(curr) {
			tmp = curr;
			curr = curr->next;
			destroy_shelf_node(tmp);
		}
	}
}

/******************************** ORDINI ********************************/
void add_order_first(orderList_t *list, order_t *order) {
	if(list->head == NULL) {
		order->next = NULL;
		list->head = list->tail = order;
	} else {
		order->next = list->head;
		list->head = order;
	}
}

void add_order_last(orderList_t *list, order_t *order) {
	if(list->head == NULL) {
		order->next = NULL;
		list->head = list->tail = order;
	} else {
		order->next = NULL;
		list->tail->next = order;
		list->tail = order;
	}
}

void add_order_ord(orderList_t *list, order_t *order, char type) {
	order_t *curr, *prec;

	prec = NULL;
	curr = list->head;
	
	if(!curr) {
		add_order_first(list, order);
	} else if(type == 't') {				// L'ordine temporale deve essere crescente.
		if(order->time < list->head->time) {		// Se il tempo dell'ordine è minore di quello della testa è un inserimento
			add_order_first(list, order);		// in testa.
		} else if(order->time > list->tail->time) {	// Se il tempo dell'ordine è maggiore di quello della coda è un inserimento
			add_order_last(list, order);		// in coda.
		} else {
			while(curr && curr->time <= order->time) {
				prec = curr;
				curr = curr->next;
			}
			prec->next = order;
			order->next = curr;
		}
	} else if(type == 'w') {						// L'ordine in base al peso deve essere decrescente.
		if(order->weight > list->head->weight) {			// Ragionamento analogo al type 't'.
			add_order_first(list, order);
		} else if(order->weight <= list->tail->weight) {
			add_order_last(list, order);
		} else {
			while(curr && curr->weight >= order->weight) {
				prec = curr;
				curr = curr->next;
			}
			prec->next = order;
			order->next = curr;
		}
	}
}

order_t* get_first_order(orderList_t *list) {
	order_t *order;

	order = list->head;
	if(list->head == list->tail) {
		list->head = list->tail = NULL;
	} else {
		list->head = list->head->next;
	}

	return order;
}

int is_order_satisfable(unsigned int time, shelf_t **warehouse, recipe_t *recipe, unsigned int orderQuantity) {
	int satisfable = 1;
	ingredient_t *ingrRecCurr;
	batch_t *batchCurr;
	shelf_t *shelfCurr;
	unsigned int ingrRecCurrQuant;

	ingrRecCurr = recipe->ingredients;				// Scorre la lista di ingredienti necessari alla preparazione
	while(ingrRecCurr && satisfable) {				// della ricetta.
		ingrRecCurrQuant = ingrRecCurr->quantity * orderQuantity;
		shelfCurr = ingrRecCurr->shelf;				// Cerca lo scaffale dell'ingrediente corrente nel magazzino.
		batchCurr = shelfCurr->batch;			// Scorre la lista dei lotti presenti nello scaffale.
		if(ingrRecCurrQuant > shelfCurr->total) {
			satisfable = 0;
		} else {
			while(batchCurr && batchCurr->expire <= time) { // Rimuove tutti i lotti scaduti che sono necessariamente
				shelfCurr->total -= batchCurr->quantity;
				shelfCurr->batch = batchCurr->next;	// all'inizio della lista se presenti.
				free(batchCurr);
				batchCurr = shelfCurr->batch;
			}
			if(ingrRecCurrQuant > shelfCurr->total) {	// Se la quantità non è sufficiente l'odine non è soddisfacibile.
				satisfable = 0;
			}
		}
		ingrRecCurr = ingrRecCurr->next;			// Passa all'ingrediente successivo nella lista della ricetta.
	}

	return satisfable;
}

void new_order(unsigned int time, recipe_t **recipes, shelf_t **warehouse, orderList_t *ordersReady, orderList_t *ordersQueue) {
	int res;
	char name[DIM];
	order_t *order;
	unsigned int quantity;

	order = malloc(sizeof(order_t));			// Alloca lo spazio necessario a rappresentare l'ordine.
	order->time = time;
	order->next = NULL;
	res = scanf("%s %u", name, &quantity);			// Legge il nome della ricetta e la quantità dell'ordine.
	order->quantity = quantity;
	order->recipe = search_recipe(name, recipes);		// Cerca la ricetta nel ricettario e la assegna all'ordine.
	if(res > 0 && order->recipe) {					// Se la ricetta è stata trovata accetta l'ordine.
		order->recipe->pendingOrders += 1;			// Incrementa il contatore di ordini pendenti.
		order->weight = order->recipe->weight * order->quantity;	// Calcola il peso totale dell'ordine.
		if(is_order_satisfable(time, warehouse, order->recipe, order->quantity)) {	// Se l'ordine è preparabile lo prepara.
			update_warehouse(warehouse, order->recipe, order->quantity);	// Rimuove dal magazzino gli ingredienti usati.
			add_order_last(ordersReady, order);				// Inserisce l'ordine nella lista di ordini pronti.
		} else {						// Altrimenti mette l'ordine in coda.
			add_order_last(ordersQueue, order);				// Inserisce l'ordine nella lista di ordini in coda.
		}
		printf("accettato\n");
	} else {						// Altrimenti rifiuta l'ordine.
		free(order);
		printf("rifiutato\n");
	}
}

void check_orders(unsigned int time, shelf_t **warehouse, orderList_t *ordersReady, orderList_t *ordersQueue) {
	order_t *curr, *prec;

	prec = NULL;
	curr = ordersQueue->head;					// Scorre tutta la lista degli ordini in attesa di preparazione.
	while(curr) {
		if(is_order_satisfable(time, warehouse, curr->recipe, curr->quantity)) {	// Se l'ordine è soddisfacibile lo prepara.
			update_warehouse(warehouse, curr->recipe, curr->quantity);	// Rimuove dal magazzino gli ingredienti usati.
			if(curr == ordersQueue->head) {				// Se curr è la testa della lista degli ordini in attesa
				ordersQueue->head = curr->next;			// bisogna cambiare il riferimento alla testa della lista.
				add_order_ord(ordersReady, curr, 't');
				curr = ordersQueue->head;
				if(!curr) {					// Se curr è NULL allora la lista è vuota quindi va
					ordersQueue->tail = NULL;		// cambiato anche il riferimento alla coda della lista.
				}
			} else if(curr == ordersQueue->tail) {			// Se curr è la coda della lista degli ordini in attesa
				add_order_ord(ordersReady, curr, 't');		// bisogna cambiare il riferimento alla coda della lista.
				prec->next = NULL;
				ordersQueue->tail = prec;
				curr = NULL;
			} else {						// Altrimenti il nodo prec punta al successivo di curr
				prec->next = curr->next;			// si inserisce curr nella lista di ordini pronti e 
				add_order_ord(ordersReady, curr, 't');		// curr diventa il nodo successivo.
				curr = prec->next;
			}
		} else {						// Altrimenti passa al successivo.
			prec = curr;
			curr = curr->next;
		}
	}
}

void free_order_list(orderList_t *list) {
	order_t *curr, *tmp;

	curr = list->head;
	while(curr) {
		tmp = curr;
		curr = curr->next;
		free(tmp);
	}
	free(list);
}

/******************************* CAMIONCINO *********************************/
void deliver(orderList_t *ordersReady, unsigned int loadWeight) {
	order_t *order, *tmp;
	orderList_t *loadList;

	loadList = malloc(sizeof(orderList_t));			// Alloca la lista degli ordini da caricare sul camioncino.
	loadList->head = loadList->tail = NULL;

	order = get_first_order(ordersReady);			// Scorre la lista degli ordini pronti aggiornando il peso ancora disponibile
	while(order && loadWeight >= order->weight) {		// ogni volta che aggiunge un ordine alla lista di carico, se il peso dell'ordine
		loadWeight -= order->weight;			// supera il peso disponibile si interrompe e riaggiunge l'ordine alla lista degli
		add_order_ord(loadList, order, 'w');		// ordini pronti.
		order = get_first_order(ordersReady);
	}
	if(order) {
		add_order_first(ordersReady, order);
	}

	if(!loadList->head) {					// Se la lista è vuota notifica che il camioncino è vuoto.
		printf("camioncino vuoto\n");
	} else {						// Altrimenti stampa la lista e la svuota mentre lo fa.
		order = loadList->head;
		while(order) {
			printf("%u %s %u\n", order->time, order->recipe->name, order->quantity);
			order->recipe->pendingOrders--;
			tmp = order;
			order = order->next;
			free(tmp);
		}
	}
	free(loadList);
}




