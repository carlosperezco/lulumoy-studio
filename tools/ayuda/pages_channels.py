"""Páginas de convolución, umbral adaptativo, canales e histograma (versión 1.1)."""
from mathml import *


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
PAGES.append({
    'id': 'filter.convolution',
    'intro': L('Filtro lineal con un núcleo K de tamaño m×n que define el usuario (hasta 15×15). Cada píxel se sustituye por la suma de sus vecinos ponderada con los valores de K. La lista «Predefinido» carga núcleos conocidos, que después se pueden editar.',
               'Linear filter with an m×n kernel K defined by the user (up to 15×15). Each pixel is replaced by the sum of its neighbours weighted by the values of K. The "Preset" list loads well-known kernels, which can then be edited.',
               "Filtro lineare con un nucleo K di dimensione m×n definito dall'utente (fino a 15×15). Ogni pixel si sostituisce con la somma dei vicini pesata con i valori di K. L'elenco «Predefinito» carica nuclei noti, che poi si possono modificare."),
    'blocks': [
        ('formula', MATH(Ipxy(), eq(), iv('sat'), par(s, times(), m(underover(o('∑'), m(ii, eq(), n(0)), m(i('m'), o('−'), n(1))), underover(o('∑'), m(jj, eq(), n(0)), m(i('n'), o('−'), n(1)))),
                                                     call(K_, ii, jj), times(), Ixy(m(x, o('+'), jj, o('−'), sub(i('a'), i('x'))), m(y, o('+'), ii, o('−'), sub(i('a'), i('y')))),
                                                     o('+'), d_)),
         L('Correlación, como en <code>cv::filter2D</code>: (a<sub>x</sub>, a<sub>y</sub>) = (⌊n/2⌋, ⌊m/2⌋) es el centro del núcleo, s el factor de normalización y d el desplazamiento. sat() redondea y recorta a [0, M].',
           'Correlation, as in <code>cv::filter2D</code>: (a<sub>x</sub>, a<sub>y</sub>) = (⌊n/2⌋, ⌊m/2⌋) is the kernel centre, s the normalisation factor and d the offset. sat() rounds and clips to [0, M].',
           'Correlazione, come in <code>cv::filter2D</code>: (a<sub>x</sub>, a<sub>y</sub>) = (⌊n/2⌋, ⌊m/2⌋) è il centro del nucleo, s il fattore di normalizzazione e d lo spostamento. sat() arrotonda e taglia a [0, M].')),
        ('formula', MATH(s, eq(), cases([
            (fr(n(1), m(o('∑'), K_)), t('si / if / se ∑K ≠ 0')),
            (n(1), t('si no / otherwise / altrimenti')),
        ]), comma(), sp_('1.5em'), d_, eq(), fr(i('p'), n(100)), times(), M),
         L('Con «Dividir por la suma» activado, un núcleo de suavizado conserva el brillo medio. Los núcleos de suma 0 (Laplaciano, Sobel, Prewitt, Scharr) no se normalizan.',
           'With "Divide by the sum" enabled, a smoothing kernel keeps the mean brightness. Kernels whose sum is 0 (Laplacian, Sobel, Prewitt, Scharr) are not normalised.',
           'Con «Dividi per la somma» attivo, un nucleo di smussamento conserva la luminosità media. I nuclei a somma 0 (Laplaciano, Sobel, Prewitt, Scharr) non si normalizzano.')),
        ('formula', MATH(sub(i('K'), i('conv')), par(ii, comma(), jj), eq(), call(K_, m(i('m'), o('−'), n(1), o('−'), ii), m(i('n'), o('−'), n(1), o('−'), jj))),
         L('La convolución en sentido estricto gira el núcleo 180°. Solo cambia el resultado en núcleos no simétricos (Sobel, relieve, movimiento): por ejemplo, Sobel X pasa a dar positivos en los bordes que oscurecen hacia la derecha.',
           'Convolution in the strict sense rotates the kernel by 180°. It only changes the result for non-symmetric kernels (Sobel, emboss, motion): Sobel X, for example, then gives positive values on edges that get darker to the right.',
           'La convoluzione in senso stretto ruota il nucleo di 180°. Cambia il risultato solo nei nuclei non simmetrici (Sobel, rilievo, movimento): ad esempio Sobel X dà allora valori positivi sui bordi che scuriscono verso destra.')),
        ('h', L('Núcleos predefinidos', 'Preset kernels', 'Nuclei predefiniti')),
        ('formula', MATH(sub(i('K'), t('Gauss')), eq(), fr(n(1), n(16)), matrix([[n(1), n(2), n(1)], [n(2), n(4), n(2)], [n(1), n(2), n(1)]]), comma(), sp_('1em'),
                         i('δ'), o('−'), sub(i('K'), t('Laplace')), eq(), matrix([[n(0), n('−1'), n(0)], [n('−1'), n(5), n('−1')], [n(0), n('−1'), n(0)]]), comma(), sp_('1em'),
                         sub(i('K'), t('Laplace')), eq(), matrix([[n(0), n(1), n(0)], [n(1), n('−4'), n(1)], [n(0), n(1), n(0)]])),
         L('Gaussiano (coeficientes binomiales; el 5×5 usa 1 4 6 4 1), realce de nitidez (δ es el impulso unidad, el núcleo identidad) y Laplaciano de 4 vecinos. La variante de 8 vecinos tiene −8 en el centro.',
           'Gaussian (binomial coefficients; the 5×5 uses 1 4 6 4 1), sharpening (δ is the unit impulse, the identity kernel) and 4-neighbour Laplacian. The 8-neighbour variant has −8 in the centre.',
           "Gaussiano (coefficienti binomiali; il 5×5 usa 1 4 6 4 1), nitidezza (δ è l'impulso unitario, il nucleo identità) e Laplaciano a 4 vicini. La variante a 8 vicini ha −8 al centro.")),
        ('formula', MATH(sub(i('K'), t('Sobel x')), eq(), matrix([[n('−1'), n(0), n(1)], [n('−2'), n(0), n(2)], [n('−1'), n(0), n(1)]]), comma(), sp_('1em'),
                         sub(i('K'), t('Prewitt x')), eq(), matrix([[n('−1'), n(0), n(1)], [n('−1'), n(0), n(1)], [n('−1'), n(0), n(1)]]), comma(), sp_('1em'),
                         sub(i('K'), t('Scharr x')), eq(), matrix([[n('−3'), n(0), n(3)], [n('−10'), n(0), n(10)], [n('−3'), n(0), n(3)]])),
         L('Derivadas horizontales (bordes verticales). Las versiones «y» son las traspuestas. Como dan valores negativos, conviene activar «Valor absoluto» o un desplazamiento del 50 %.',
           'Horizontal derivatives (vertical edges). The "y" versions are the transposes. Since they give negative values, enable "Absolute value" or use a 50 % offset.',
           'Derivate orizzontali (bordi verticali). Le versioni «y» sono le trasposte. Poiché danno valori negativi, conviene attivare «Valore assoluto» o uno spostamento del 50 %.')),
    ],
    'params': {
        'kernel': L('K: tamaño m×n (de 1 a 15, no hace falta que sea impar ni cuadrado) y valores. Se admite la coma decimal; una casilla vacía vale 0. Al cambiar el tamaño, los valores se conservan centrados.',
                    'K: size m×n (1 to 15, it need not be odd or square) and values. A decimal comma is accepted; an empty cell counts as 0. When the size changes, the values are kept centred.',
                    'K: dimensione m×n (da 1 a 15, non deve essere dispari né quadrata) e valori. Si accetta la virgola decimale; una casella vuota vale 0. Cambiando la dimensione, i valori restano centrati.'),
        'normalize': L('Usa s = 1/∑K cuando la suma no es 0.', 'Uses s = 1/∑K when the sum is not 0.', 'Usa s = 1/∑K quando la somma non è 0.'),
        'flip': L('Gira K 180° (convolución estricta en lugar de correlación).', 'Rotates K by 180° (strict convolution instead of correlation).', 'Ruota K di 180° (convoluzione stretta invece della correlazione).'),
        'absolute': L('Toma |·| de la suma antes de sumar d y recortar: los bordes en ambos sentidos quedan claros.',
                      'Takes |·| of the sum before adding d and clipping: edges in both directions become bright.',
                      'Prende |·| della somma prima di aggiungere d e tagliare: i bordi in entrambe le direzioni diventano chiari.'),
        'offset': L('p, desplazamiento d en % de M. Con 50 % el valor 0 queda en gris medio.', 'p, offset d in % of M. With 50 % the value 0 becomes mid grey.', 'p, spostamento d in % di M. Con 50 % il valore 0 diventa grigio medio.'),
        'border': L('Cómo se completan los píxeles que caen fuera de la imagen (el esquema muestra el borde izquierdo).',
                    'How pixels falling outside the image are filled in (the sketch shows the left edge).',
                    "Come si completano i pixel che cadono fuori dall'immagine (lo schema mostra il bordo sinistro)."),
    },
    'note': L('OpenCV usa la transformada de Fourier automáticamente con núcleos grandes, así que un 15×15 no es mucho más lento que uno pequeño.',
              'OpenCV switches to the Fourier transform automatically for large kernels, so a 15×15 kernel is not much slower than a small one.',
              'OpenCV passa automaticamente alla trasformata di Fourier con nuclei grandi, quindi un 15×15 non è molto più lento di uno piccolo.'),
    'see': ['filter.gaussian', 'filter.box', 'filter.sharpen'],
})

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
    ],
    'params': {'channel': L('c, el canal que se conserva.', 'c, the channel that is kept.', 'c, il canale che si conserva.')},
    'see': ['channels.reorder', 'histogram'],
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
    'see': ['filter.brightness_contrast', 'histogram'],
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
    'see': ['channels.extract'],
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
    ],
    'params': {},
    'see': ['filter.threshold', 'channels.levels'],
})

# --------------------------------------------------------------------------- Otsu (se añade a la página de umbral)
OTSU_BLOCK = ('formula', MATH(sup(T_, o('*')), eq(), m(under(iv('arg max'), T_), sp_('0.2em'), call(sub(w_, n(0)), T_), call(sub(w_, n(1)), T_), sup(brk(call(sub(mu, n(0)), T_), o('−'), call(sub(mu, n(1)), T_)), n(2)))),
              L('Método de Otsu (1979): el nivel separa el histograma de la luminancia en dos clases (≤ T y &gt; T) con pesos ω<sub>0</sub>, ω<sub>1</sub> y medias μ<sub>0</sub>, μ<sub>1</sub>, y maximiza la varianza entre clases. Funciona bien cuando el histograma tiene dos picos (objeto y fondo). Es el mismo cálculo que <code>THRESH_OTSU</code> de OpenCV, también en 16 bits.',
                'Otsu\'s method (1979): the level splits the luminance histogram into two classes (≤ T and &gt; T) with weights ω<sub>0</sub>, ω<sub>1</sub> and means μ<sub>0</sub>, μ<sub>1</sub>, and maximises the between-class variance. It works well when the histogram has two peaks (object and background). It is the same computation as OpenCV\'s <code>THRESH_OTSU</code>, also in 16 bits.',
                'Metodo di Otsu (1979): il livello divide l\'istogramma della luminanza in due classi (≤ T e &gt; T) con pesi ω<sub>0</sub>, ω<sub>1</sub> e medie μ<sub>0</sub>, μ<sub>1</sub>, e massimizza la varianza tra le classi. Funziona bene quando l\'istogramma ha due picchi (oggetto e sfondo). È lo stesso calcolo di <code>THRESH_OTSU</code> di OpenCV, anche a 16 bit.'))
