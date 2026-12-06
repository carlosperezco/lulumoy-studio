"""Páginas de convolución, umbral adaptativo, canales e histograma (versión 1.1)."""
from mathml import *
import pages_convolucion


def L(es, en, it):
    return {'es': es, 'en': en, 'it': it}


PAGES = []
ii, jj = i('i'), i('j')
K_, T_, C_, N_ = i('K'), i('T'), i('C'), i('N')
c_, g_, b_, d_ = i('c'), i('g'), i('b'), i('d')
h_, v_ = i('h'), i('v')
mu, sig2 = i('μ'), sup(i('σ'), n(2))
w_ = i('ω')

# --------------------------------------------------------------------------- convolución
PAGES.append(pages_convolucion.PAGE)

# --------------------------------------------------------------------------- umbral adaptativo
PAGES.append({
    'id': 'filter.adaptive_threshold',
    'intro': L('Umbral distinto para cada píxel, calculado a partir de su entorno. Funciona mejor que un umbral fijo con iluminación desigual (documentos fotografiados, sombras).',
               'A different threshold for each pixel, computed from its neighbourhood. It works better than a fixed threshold under uneven lighting (photographed documents, shadows).',
               "Una soglia diversa per ogni pixel, calcolata dal suo intorno. Funziona meglio di una soglia fissa con illuminazione non uniforme (documenti fotografati, ombre)."),
    'blocks': [
        ('formula', MATH(call(T_, x, y), eq(), call(mu, x, y), o('−'), C_, comma(), sp_('1em'), C_, eq(), fr(c_, n(100)), times(), M),
         L('μ(x, y) es la media local en una ventana de b×b píxeles centrada en (x, y).', 'μ(x, y) is the local mean in a b×b window centred on (x, y).', 'μ(x, y) è la media locale in una finestra di b×b pixel centrata in (x, y).')),
        ('formula', MATH(Ipxy(), eq(), cases([
            (M, m(t('si / if / se '), Ixy(), o('&gt;'), call(T_, x, y))),
            (n(0), t('si no / otherwise / altrimenti')),
        ])), L('Con «Invertir» se intercambian 0 y M.', 'With "Invert", 0 and M are swapped.', 'Con «Inverti» si scambiano 0 e M.')),
        ('formula', MATH(call(mu, x, y), eq(), fr(n(1), sup(b_, n(2))), sum2(m(o('−'), r), r), Ixy(m(x, o('+'), jj), m(y, o('+'), ii)), comma(), sp_('1em'), r, eq(), fr(m(b_, o('−'), n(1)), n(2))),
         L('Media uniforme. Se calcula con sumas deslizantes por filas y columnas, así que el tiempo no depende del tamaño de la ventana. En los bordes se repite el último píxel.',
           'Uniform mean. It is computed with running sums along rows and columns, so the time does not depend on the window size. At the borders the last pixel is repeated.',
           'Media uniforme. Si calcola con somme scorrevoli per righe e colonne, quindi il tempo non dipende dalla dimensione della finestra. Ai bordi si ripete l\'ultimo pixel.')),
        ('text', L('Con la media gaussiana, μ es el resultado de un desenfoque gaussiano de lado b y σ = 0,3((b − 1)/2 − 1) + 0,8, de modo que los vecinos cercanos pesan más.',
                   'With the Gaussian mean, μ is the result of a Gaussian blur of side b and σ = 0.3((b − 1)/2 − 1) + 0.8, so nearby neighbours weigh more.',
                   'Con la media gaussiana, μ è il risultato di una sfocatura gaussiana di lato b e σ = 0,3((b − 1)/2 − 1) + 0,8, così i vicini più prossimi pesano di più.')),
        ('formula', MATH(call(i('S'), x, y), eq(), m(under(o('∑'), m(prime(x), o('≤'), x, comma(), prime(y), o('≤'), y)), call(I, prime(x), prime(y)))),
         L('Suma acumulada (tabla de áreas sumadas o imagen integral): con ella, la suma de cualquier rectángulo se obtiene con 4 valores, sea cual sea su tamaño. Lulumoy usa la misma idea con sumas acumuladas por columnas y filas, y por eso una ventana de 401×401 tarda lo mismo que una de 3×3.',
           'Cumulative sum (summed-area table or integral image): with it, the sum over any rectangle takes 4 values, whatever its size. Lulumoy uses the same idea with running sums along columns and rows, which is why a 401×401 window takes as long as a 3×3 one.',
           'Somma cumulativa (tabella delle aree sommate o immagine integrale): con essa la somma su qualsiasi rettangolo si ottiene con 4 valori, qualunque sia la sua dimensione. Lulumoy usa la stessa idea con somme scorrevoli per colonne e righe, ed è per questo che una finestra 401×401 richiede lo stesso tempo di una 3×3.')),
        ('text', L('<b>Historia.</b> Chow y Kaneko (1972) ya dividían radiografías del corazón en bloques con un umbral propio cada uno. Niblack (1986) propuso T = μ + k·σ con la desviación típica local, y Sauvola y Pietikäinen (2000) la adaptaron a documentos. Pierre Wellner (1993) usó medias móviles para leer documentos con una cámara en el <i>DigitalDesk</i> de Xerox, y Bradley y Roth (2007) lo hicieron rápido con la imagen integral, una idea de Crow (1984) para texturas en gráficos por ordenador. La versión de OpenCV, y la de Lulumoy, es T = μ − C.',
                   '<b>History.</b> Chow and Kaneko (1972) already split X-ray images of the heart into blocks, each with its own threshold. Niblack (1986) proposed T = μ + k·σ with the local standard deviation, and Sauvola and Pietikäinen (2000) adapted it to documents. Pierre Wellner (1993) used moving averages to read documents with a camera on Xerox\'s <i>DigitalDesk</i>, and Bradley and Roth (2007) made it fast with the integral image, an idea from Crow (1984) for textures in computer graphics. The OpenCV version, and Lulumoy\'s, is T = μ − C.',
                   '<b>Storia.</b> Chow e Kaneko (1972) dividevano già le radiografie del cuore in blocchi, ognuno con una propria soglia. Niblack (1986) propose T = μ + k·σ con la deviazione standard locale, e Sauvola e Pietikäinen (2000) la adattarono ai documenti. Pierre Wellner (1993) usò medie mobili per leggere documenti con una fotocamera sul <i>DigitalDesk</i> di Xerox, e Bradley e Roth (2007) lo resero veloce con l\'immagine integrale, un\'idea di Crow (1984) per le texture nella grafica al computer. La versione di OpenCV, e quella di Lulumoy, è T = μ − C.')),
    ],
    'params': {
        'method': L('Media uniforme o gaussiana.', 'Uniform or Gaussian mean.', 'Media uniforme o gaussiana.'),
        'block': L('b, lado de la ventana (impar). Debe ser mayor que los detalles que se quieren separar del fondo, por ejemplo el grosor de las letras.',
                   'b, side of the window (odd). It should be larger than the details to separate from the background, such as the thickness of the letters.',
                   'b, lato della finestra (dispari). Deve essere più grande dei dettagli da separare dallo sfondo, ad esempio lo spessore delle lettere.'),
        'offset': L('c, constante C en % de M. Valores positivos dejan en blanco las zonas casi uniformes y reducen el ruido; valores negativos hacen lo contrario.',
                    'c, constant C in % of M. Positive values turn nearly uniform areas white and reduce noise; negative values do the opposite.',
                    "c, costante C in % di M. Valori positivi rendono bianche le zone quasi uniformi e riducono il rumore; valori negativi fanno il contrario."),
        'invert': L('Objetos oscuros en blanco sobre fondo negro.', 'Dark objects in white on a black background.', 'Oggetti scuri in bianco su sfondo nero.'),
    },
    'note': L('Equivale a <code>cv::adaptiveThreshold</code>, pero trabaja también en 16 bits y en cada canal de color, y no redondea la media: en 8 bits alrededor del 1 % de los píxeles, los que quedan justo en el límite, pueden diferir.',
              'Equivalent to <code>cv::adaptiveThreshold</code>, but it also works in 16 bits and on each colour channel, and it does not round the mean: in 8 bits about 1 % of the pixels, those right at the limit, may differ.',
              "Equivale a <code>cv::adaptiveThreshold</code>, ma funziona anche a 16 bit e su ogni canale a colori, e non arrotonda la media: a 8 bit circa l'1 % dei pixel, quelli proprio al limite, può differire."),
    'see': ['filter.threshold', 'histogram'],
    'refs': ['ocv_threshold', 'chow', 'niblack', 'wellner', 'sauvola', 'crow', 'bradley', 'gonzalez'],
})

# --------------------------------------------------------------------------- canales
PAGES.append({
    'id': 'channels.extract',
    'intro': L('Convierte la imagen en una de grises con los valores de un solo canal. Para guardar los canales R, G y B (y alfa) en archivos separados de una vez, use <b>Archivo › Guardar canales por separado</b>.',
               'Turns the image into a grayscale one holding the values of a single channel. To save the R, G and B (and alpha) channels to separate files in one go, use <b>File › Save channels separately</b>.',
               "Trasforma l'immagine in una a toni di grigio con i valori di un solo canale. Per salvare i canali R, G e B (e alfa) in file separati in una volta sola, usi <b>File › Salva i canali separatamente</b>."),
    'blocks': [
        ('formula', MATH(Ipxy(), eq(), sub(I, c_), par(x, comma(), y), comma(), sp_('1em'), c_, o('∈'), brace(i('R'), comma(), i('G'), comma(), i('B'), comma(), i('A'))),
         L('La profundidad (8 o 16 bits) no cambia. Requiere una imagen en color; el alfa, una imagen con transparencia.',
           'The bit depth (8 or 16 bits) does not change. It requires a colour image; alpha requires an image with transparency.',
           "La profondità (8 o 16 bit) non cambia. Richiede un'immagine a colori; l'alfa, un'immagine con trasparenza.")),
        ('text', L('<b>Historia.</b> Una imagen en color son tres imágenes de grises, una por cada luz primaria. James Clerk Maxwell lo demostró en 1861 proyectando juntas tres fotografías de una cinta escocesa, tomadas con filtros rojo, verde y azul. Entre 1905 y 1915, Serguéi Prokudin-Gorski fotografió el Imperio ruso con el mismo método: sus placas, conservadas en la Biblioteca del Congreso de EE. UU., son exactamente los canales R, G y B que muestra esta operación.',
                   '<b>History.</b> A colour image is three grayscale images, one for each primary light. James Clerk Maxwell showed it in 1861 by projecting together three photographs of a tartan ribbon taken through red, green and blue filters. Between 1905 and 1915 Sergey Prokudin-Gorsky photographed the Russian Empire with the same method: his plates, kept at the US Library of Congress, are exactly the R, G and B channels this operation shows.',
                   '<b>Storia.</b> Un\'immagine a colori sono tre immagini a toni di grigio, una per ogni luce primaria. James Clerk Maxwell lo dimostrò nel 1861 proiettando insieme tre fotografie di un nastro scozzese scattate con filtri rosso, verde e blu. Tra il 1905 e il 1915 Sergej Prokudin-Gorskij fotografò l\'Impero russo con lo stesso metodo: le sue lastre, conservate alla Biblioteca del Congresso degli Stati Uniti, sono esattamente i canali R, G e B che mostra questa operazione.')),
    ],
    'params': {'channel': L('c, el canal que se conserva.', 'c, the channel that is kept.', 'c, il canale che si conserva.')},
    'see': ['channels.reorder', 'histogram'],
    'refs': ['maxwell', 'prokudin', 'gonzalez'],
})

PAGES.append({
    'id': 'channels.invert',
    'intro': L('Negativo de los canales elegidos; los demás no cambian.', 'Negative of the chosen channels; the others do not change.', 'Negativo dei canali scelti; gli altri non cambiano.'),
    'blocks': [
        ('formula', MATH(sub(Ip, c_), eq(), M, o('−'), sub(I, c_)),
         L('Invertir R, G y B da el negativo fotográfico. Invertir un solo canal da su color complementario (por ejemplo, invertir B convierte el blanco en amarillo).',
           'Inverting R, G and B gives the photographic negative. Inverting a single channel gives its complementary colour (inverting B, for example, turns white into yellow).',
           'Invertire R, G e B dà il negativo fotografico. Invertire un solo canale dà il suo colore complementare (ad esempio, invertire B trasforma il bianco in giallo).')),
    ],
    'params': {
        'red': L('Invertir R.', 'Invert R.', 'Inverti R.'),
        'green': L('Invertir G.', 'Invert G.', 'Inverti G.'),
        'blue': L('Invertir B.', 'Invert B.', 'Inverti B.'),
        'alpha': L('Invertir la transparencia (lo opaco pasa a transparente). En imágenes de grises se invierte el único canal.',
                   'Invert the transparency (opaque becomes transparent). On grayscale images the single channel is inverted.',
                   'Inverti la trasparenza (ciò che è opaco diventa trasparente). Nelle immagini a toni di grigio si inverte l\'unico canale.'),
    },
})

PAGES.append({
    'id': 'channels.levels',
    'intro': L('Transformación lineal independiente en cada canal de color. Sirve para corregir dominantes de color o el balance de blancos.',
               'Independent linear transform on each colour channel. It is useful to correct colour casts or the white balance.',
               'Trasformazione lineare indipendente su ogni canale a colori. Serve a correggere dominanti di colore o il bilanciamento del bianco.'),
    'blocks': [
        ('formula', MATH(sub(Ip, c_), eq(), iv('sat'), par(sub(g_, c_), times(), sub(I, c_), o('+'), fr(sub(i('o'), c_), n(100)), times(), M), comma(), sp_('1em'), c_, o('∈'), brace(i('R'), comma(), i('G'), comma(), i('B'))),
         L('Se aplica con una tabla de consulta (LUT) por canal: en 8 bits son 256 valores, en 16 bits 65536. El alfa no cambia.',
           'It is applied with a lookup table (LUT) per channel: 256 values in 8 bits, 65536 in 16 bits. Alpha does not change.',
           'Si applica con una tabella di consultazione (LUT) per canale: 256 valori a 8 bit, 65536 a 16 bit. L\'alfa non cambia.')),
        ('formula', MATH(sub(g_, c_), eq(), fr(i('m̄'), sub(i('m̄'), c_))),
         L('Balance de blancos «mundo gris»: con m̄<sub>c</sub> la media del canal (ventana Histograma) y m̄ la media de las tres, las ganancias igualan las medias.',
           '"Grey world" white balance: with m̄<sub>c</sub> the channel mean (Histogram window) and m̄ the mean of the three, these gains equalise the means.',
           'Bilanciamento del bianco «mondo grigio»: con m̄<sub>c</sub> la media del canale (finestra Istogramma) e m̄ la media dei tre, questi guadagni uguagliano le medie.')),
    ],
    'params': {
        'gain_r': L('g<sub>R</sub>, de 0 a 8.', 'g<sub>R</sub>, 0 to 8.', 'g<sub>R</sub>, da 0 a 8.'),
        'offset_r': L('o<sub>R</sub>, de −100 a 100 %.', 'o<sub>R</sub>, −100 to 100 %.', 'o<sub>R</sub>, da −100 a 100 %.'),
        'gain_g': L('g<sub>G</sub>.', 'g<sub>G</sub>.', 'g<sub>G</sub>.'),
        'offset_g': L('o<sub>G</sub>.', 'o<sub>G</sub>.', 'o<sub>G</sub>.'),
        'gain_b': L('g<sub>B</sub>.', 'g<sub>B</sub>.', 'g<sub>B</sub>.'),
        'offset_b': L('o<sub>B</sub>.', 'o<sub>B</sub>.', 'o<sub>B</sub>.'),
    },
    'note': L('Los valores de un archivo de imagen normal están codificados con la curva del estándar sRGB, no son proporcionales a la luz. Las ganancias actúan sobre esos valores codificados: corrigen bien una dominante de color, pero no son una corrección física exacta, que exigiría pasar antes a valores lineales.',
              'The values of an ordinary image file are encoded with the curve of the sRGB standard; they are not proportional to light. The gains act on those encoded values: they correct a colour cast well, but they are not an exact physical correction, which would require converting to linear values first.',
              'I valori di un normale file immagine sono codificati con la curva dello standard sRGB, non sono proporzionali alla luce. I guadagni agiscono su quei valori codificati: correggono bene una dominante di colore, ma non sono una correzione fisica esatta, che richiederebbe di passare prima a valori lineari.'),
    'see': ['filter.brightness_contrast', 'histogram'],
    'refs': ['buchsbaum', 'srgb', 'gonzalez'],
})

PAGES.append({
    'id': 'channels.reorder',
    'intro': L('Cada canal de salida toma el valor de un canal de entrada, o una constante. Permite intercambiar canales (RGB → BGR), duplicarlos o anularlos.',
               'Each output channel takes the value of an input channel, or a constant. It can swap channels (RGB → BGR), duplicate them or blank them.',
               "Ogni canale di uscita prende il valore di un canale d'ingresso, o una costante. Permette di scambiare i canali (RGB → BGR), duplicarli o annullarli."),
    'blocks': [
        ('formula', MATH(sub(Ip, c_), eq(), cases([
            (sub(I, sub(i('f'), c_)), m(t('si / if / se '), sub(i('f'), c_), o('∈'), brace(i('R'), comma(), i('G'), comma(), i('B')))),
            (n(0), t('Cero / Zero')),
            (M, t('Máximo / Maximum / Massimo')),
        ])), L('Ejemplos: R←R, G←Cero, B←Cero deja solo el rojo; R←G, G←G, B←G pasa el verde a grises sin cambiar el formato. El alfa no cambia.',
               'Examples: R←R, G←Zero, B←Zero keeps only red; R←G, G←G, B←G shows green as gray without changing the format. Alpha does not change.',
               'Esempi: R←R, G←Zero, B←Zero lascia solo il rosso; R←G, G←G, B←G mostra il verde in grigio senza cambiare formato. L\'alfa non cambia.')),
    ],
    'params': {
        'red_from': L('f<sub>R</sub>.', 'f<sub>R</sub>.', 'f<sub>R</sub>.'),
        'green_from': L('f<sub>G</sub>.', 'f<sub>G</sub>.', 'f<sub>G</sub>.'),
        'blue_from': L('f<sub>B</sub>.', 'f<sub>B</sub>.', 'f<sub>B</sub>.'),
    },
    'note': L('OpenCV guarda los píxeles en memoria en el orden B, G, R; Lulumoy muestra siempre los nombres R, G y B y hace la conversión por usted.',
              'OpenCV stores pixels in memory in the order B, G, R; Lulumoy always shows the names R, G and B and does the conversion for you.',
              'OpenCV memorizza i pixel nell\'ordine B, G, R; Lulumoy mostra sempre i nomi R, G e B e fa la conversione per lei.'),
    'see': ['channels.extract'],
    'refs': ['maxwell', 'gonzalez'],
})

# --------------------------------------------------------------------------- histograma
PAGES.append({
    'id': 'histogram',
    'title': L('Histograma', 'Histogram', 'Istogramma'),
    'intro': L('<b>Ver › Histograma</b> (Ctrl+H) abre una ventana que muestra cuántos píxeles tiene cada nivel de intensidad, por canal, y se actualiza al aplicar operaciones. Al pasar el ratón se ve el nivel y el número de píxeles.',
               '<b>View › Histogram</b> (Ctrl+H) opens a window showing how many pixels have each intensity level, per channel; it updates as operations are applied. Hovering shows the level and the number of pixels.',
               "<b>Visualizza › Istogramma</b> (Ctrl+H) apre una finestra che mostra quanti pixel hanno ogni livello d'intensità, per canale, e si aggiorna applicando operazioni. Passando il mouse si vedono il livello e il numero di pixel."),
    'blocks': [
        ('formula', MATH(call(sub(h_, c_), v_), eq(), absv(brace(par(x, comma(), y), o(':'), sub(I, c_), par(x, comma(), y), eq(), v_)), comma(), sp_('1em'), v_, eq(), n(0), comma(), o('…'), comma(), M),
         L('El recuento es exacto: 256 niveles en 8 bits y 65536 en 16 bits. En 16 bits el gráfico agrupa los niveles en 256 barras, pero las estadísticas usan todos.',
           'The count is exact: 256 levels in 8 bits and 65536 in 16 bits. In 16 bits the chart groups the levels into 256 bars, but the statistics use all of them.',
           'Il conteggio è esatto: 256 livelli a 8 bit e 65536 a 16 bit. A 16 bit il grafico raggruppa i livelli in 256 barre, ma le statistiche li usano tutti.')),
        ('formula', MATH(mu, eq(), fr(n(1), N_), underover(o('∑'), m(v_, eq(), n(0)), M), v_, call(h_, v_), comma(), sp_('1em'),
                         sig2, eq(), fr(n(1), N_), underover(o('∑'), m(v_, eq(), n(0)), M), sup(v_, n(2)), call(h_, v_), o('−'), sup(mu, n(2))),
         L('Media y desviación típica (de la población) con N = W·H píxeles. La mediana es el menor nivel cuyo recuento acumulado llega a ⌈N/2⌉.',
           'Mean and (population) standard deviation with N = W·H pixels. The median is the smallest level whose cumulative count reaches ⌈N/2⌉.',
           'Media e deviazione standard (della popolazione) con N = W·H pixel. La mediana è il livello più piccolo il cui conteggio cumulativo raggiunge ⌈N/2⌉.')),
        ('text', L('La escala logarítmica dibuja log(1 + h) y hace visibles los niveles con pocos píxeles. Las casillas R, G y B ocultan o muestran cada curva; en grises hay una sola.',
                   'The logarithmic scale plots log(1 + h) and makes levels with few pixels visible. The R, G and B boxes hide or show each curve; grayscale images have a single one.',
                   'La scala logaritmica disegna log(1 + h) e rende visibili i livelli con pochi pixel. Le caselle R, G e B nascondono o mostrano ogni curva; in grigio ce n\'è una sola.')),
        ('text', L('<b>Historia.</b> La palabra «histograma» la introdujo el estadístico Karl Pearson en sus clases de 1891 y la publicó en 1895. En imagen digital es la herramienta básica para leer la exposición y el contraste: una imagen oscura acumula los recuentos a la izquierda, una sobreexpuesta a la derecha, y un histograma con dos picos separados indica que un umbral (por ejemplo el de Otsu) separará bien objeto y fondo.',
                   '<b>History.</b> The word "histogram" was introduced by the statistician Karl Pearson in his 1891 lectures and published in 1895. In digital imaging it is the basic tool to read exposure and contrast: a dark image piles the counts on the left, an overexposed one on the right, and a histogram with two separate peaks shows that a threshold (Otsu\'s, for example) will separate object and background well.',
                   '<b>Storia.</b> La parola «istogramma» fu introdotta dallo statistico Karl Pearson nelle sue lezioni del 1891 e pubblicata nel 1895. Nell\'immagine digitale è lo strumento di base per leggere esposizione e contrasto: un\'immagine scura accumula i conteggi a sinistra, una sovraesposta a destra, e un istogramma con due picchi separati indica che una soglia (ad esempio quella di Otsu) separerà bene oggetto e sfondo.')),
    ],
    'params': {},
    'see': ['filter.threshold', 'channels.levels'],
    'refs': ['pearson', 'otsu', 'gonzalez'],
})

# --------------------------------------------------------------------------- Otsu (se añade a la página de umbral)
OTSU_BLOCK = ('formula', MATH(sup(T_, o('*')), eq(), m(under(iv('arg max'), T_), sp_('0.2em'), call(sub(w_, n(0)), T_), call(sub(w_, n(1)), T_), sup(brk(call(sub(mu, n(0)), T_), o('−'), call(sub(mu, n(1)), T_)), n(2)))),
              L('Método de Otsu (1979): el nivel separa el histograma de la luminancia en dos clases (≤ T y &gt; T) con pesos ω<sub>0</sub>, ω<sub>1</sub> y medias μ<sub>0</sub>, μ<sub>1</sub>, y maximiza la varianza entre clases. Funciona bien cuando el histograma tiene dos picos (objeto y fondo). Es el mismo cálculo que <code>THRESH_OTSU</code> de OpenCV, también en 16 bits. Nobuyuki Otsu lo publicó en 1979 y sigue siendo el umbral automático más usado: no necesita ningún parámetro.',
                'Otsu\'s method (1979): the level splits the luminance histogram into two classes (≤ T and &gt; T) with weights ω<sub>0</sub>, ω<sub>1</sub> and means μ<sub>0</sub>, μ<sub>1</sub>, and maximises the between-class variance. It works well when the histogram has two peaks (object and background). It is the same computation as OpenCV\'s <code>THRESH_OTSU</code>, also in 16 bits. Nobuyuki Otsu published it in 1979 and it is still the most widely used automatic threshold: it needs no parameter.',
                'Metodo di Otsu (1979): il livello divide l\'istogramma della luminanza in due classi (≤ T e &gt; T) con pesi ω<sub>0</sub>, ω<sub>1</sub> e medie μ<sub>0</sub>, μ<sub>1</sub>, e massimizza la varianza tra le classi. Funziona bene quando l\'istogramma ha due picchi (oggetto e sfondo). È lo stesso calcolo di <code>THRESH_OTSU</code> di OpenCV, anche a 16 bit. Nobuyuki Otsu lo pubblicò nel 1979 ed è ancora la soglia automatica più usata: non richiede alcun parametro.'))
