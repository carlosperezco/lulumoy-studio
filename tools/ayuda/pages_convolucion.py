"""Página de la convolución: definición, propiedades, cada núcleo predefinido e historia."""
from mathml import *


def L(es, en, it):
    return {'es': es, 'en': en, 'it': it}


ii, jj = i('i'), i('j')
K_, D_, G_, u_, v_, d_ = i('K'), i('D'), i('G'), i('u'), i('v'), i('d')
lam = i('λ')
delta = i('δ')
F_ = i('𝓕')
nabla2 = sup(o('∇'), n(2))


def mat(rows):
    return matrix([[n(c) if not str(c).startswith('-') else n('−' + str(c)[1:]) for c in r] for r in rows])


def col(*vals):
    return mat([[v] for v in vals])


def row(*vals):
    return mat([list(vals)])


def ddx(f):
    return fr(m(o('∂'), f), m(o('∂'), i('x')))


def d2(f, var):
    return fr(m(sup(o('∂'), n(2)), f), m(o('∂'), sup(i(var), n(2))))


conv = o('∗')

PAGE = {
    'id': 'filter.convolution',
    'intro': L(
        'Filtro lineal con un núcleo K de tamaño m×n que define el usuario (hasta 15×15). Cada píxel se sustituye por la suma de sus vecinos ponderada con los valores de K. Con la misma operación se suaviza, se realza, se detectan bordes o se crean efectos: solo cambia el núcleo. La lista «Predefinido» carga los núcleos clásicos que se explican abajo, y después se pueden editar.',
        'Linear filter with an m×n kernel K defined by the user (up to 15×15). Each pixel is replaced by the sum of its neighbours weighted by the values of K. The same operation smooths, sharpens, detects edges or creates effects: only the kernel changes. The "Preset" list loads the classic kernels explained below, which can then be edited.',
        "Filtro lineare con un nucleo K di dimensione m×n definito dall'utente (fino a 15×15). Ogni pixel si sostituisce con la somma dei vicini pesata con i valori di K. Con la stessa operazione si smussa, si aumenta la nitidezza, si rilevano i bordi o si creano effetti: cambia solo il nucleo. L'elenco «Predefinito» carica i nuclei classici spiegati più sotto, che poi si possono modificare."),
    'blocks': [
        ('h', L('Definición', 'Definition', 'Definizione')),
        ('formula', MATH(Ipxy(), eq(), iv('sat'), par(s, times(),
                                                       m(underover(o('∑'), m(ii, eq(), n(0)), m(i('m'), o('−'), n(1))), underover(o('∑'), m(jj, eq(), n(0)), m(i('n'), o('−'), n(1)))),
                                                       call(K_, ii, jj), times(), Ixy(m(x, o('+'), jj, o('−'), sub(i('a'), i('x'))), m(y, o('+'), ii, o('−'), sub(i('a'), i('y')))),
                                                       o('+'), d_)),
         L('Correlación, como en <code>cv::filter2D</code>: (a<sub>x</sub>, a<sub>y</sub>) = (⌊n/2⌋, ⌊m/2⌋) es el centro del núcleo, s el factor de normalización y d el desplazamiento. sat() redondea y recorta a [0, M].',
           'Correlation, as in <code>cv::filter2D</code>: (a<sub>x</sub>, a<sub>y</sub>) = (⌊n/2⌋, ⌊m/2⌋) is the kernel centre, s the normalisation factor and d the offset. sat() rounds and clips to [0, M].',
           'Correlazione, come in <code>cv::filter2D</code>: (a<sub>x</sub>, a<sub>y</sub>) = (⌊n/2⌋, ⌊m/2⌋) è il centro del nucleo, s il fattore di normalizzazione e d lo spostamento. sat() arrotonda e taglia a [0, M].')),
        ('formula', MATH(s, eq(), cases([
            (fr(n(1), m(o('∑'), K_)), t('si / if / se ∑K ≠ 0')),
            (n(1), t('si no / otherwise / altrimenti')),
        ]), comma(), sp_('1.5em'), d_, eq(), fr(i('p'), n(100)), times(), M),
         L('Con «Dividir por la suma» activado, un núcleo de suavizado conserva el brillo medio. Los núcleos de suma 0 (Laplaciano, Sobel, Prewitt, Scharr) no se normalizan: su resultado es una diferencia, que puede ser negativa.',
           'With "Divide by the sum" enabled, a smoothing kernel keeps the mean brightness. Kernels whose sum is 0 (Laplacian, Sobel, Prewitt, Scharr) are not normalised: their result is a difference, which can be negative.',
           'Con «Dividi per la somma» attivo, un nucleo di smussamento conserva la luminosità media. I nuclei a somma 0 (Laplaciano, Sobel, Prewitt, Scharr) non si normalizzano: il loro risultato è una differenza, che può essere negativa.')),
        ('formula', MATH(sub(i('K'), i('conv')), par(ii, comma(), jj), eq(), call(K_, m(i('m'), o('−'), n(1), o('−'), ii), m(i('n'), o('−'), n(1), o('−'), jj))),
         L('La convolución en sentido estricto gira el núcleo 180°. Solo cambia el resultado en núcleos no simétricos (Sobel, relieve, movimiento): Sobel X, por ejemplo, pasa a dar positivos en los bordes que oscurecen hacia la derecha.',
           'Convolution in the strict sense rotates the kernel by 180°. It only changes the result for non-symmetric kernels (Sobel, emboss, motion): Sobel X, for example, then gives positive values on edges that get darker to the right.',
           'La convoluzione in senso stretto ruota il nucleo di 180°. Cambia il risultato solo nei nuclei non simmetrici (Sobel, rilievo, movimento): Sobel X, ad esempio, dà allora valori positivi sui bordi che scuriscono verso destra.')),

        ('h', L('Propiedades', 'Properties', 'Proprietà')),
        ('formula', MATH(sub(K_, n(2)), conv, par(sub(K_, n(1)), conv, I), eq(), par(sub(K_, n(2)), conv, sub(K_, n(1))), conv, I, comma(), sp_('1.5em'),
                         K_, conv, par(i('a'), I, o('+'), i('b'), i('J')), eq(), i('a'), par(K_, conv, I), o('+'), i('b'), par(K_, conv, i('J'))),
         L('La convolución es lineal e invariante a la traslación, y es asociativa: aplicar dos filtros seguidos equivale a aplicar un solo núcleo, su convolución. Por eso un desenfoque de caja repetido tres o cuatro veces se parece mucho a uno gaussiano.',
           'Convolution is linear and shift-invariant, and it is associative: applying two filters in a row is the same as applying a single kernel, their convolution. This is why a box blur repeated three or four times looks very much like a Gaussian one.',
           'La convoluzione è lineare e invariante per traslazione, ed è associativa: applicare due filtri di seguito equivale ad applicare un solo nucleo, la loro convoluzione. Per questo una sfocatura a scatola ripetuta tre o quattro volte somiglia molto a una gaussiana.')),
        ('formula', MATH(K_, eq(), u_, sup(v_, i('T')), sp_('0.6em'), o('⇒'), sp_('0.6em'), K_, conv, I, eq(), u_, conv, par(sup(v_, i('T')), conv, I)),
         L('Un núcleo separable (producto de una columna u por una fila v<sup>T</sup>) se aplica en dos pasadas de una dimensión: m + n multiplicaciones por píxel en lugar de m·n. Los núcleos de caja, gaussianos, Sobel, Prewitt y Scharr son separables; por ejemplo, 15×15 pasa de 225 a 30 operaciones.',
           'A separable kernel (the product of a column u and a row v<sup>T</sup>) is applied in two one-dimensional passes: m + n multiplications per pixel instead of m·n. Box, Gaussian, Sobel, Prewitt and Scharr kernels are separable; a 15×15 kernel, for example, goes from 225 to 30 operations.',
           'Un nucleo separabile (prodotto di una colonna u per una riga v<sup>T</sup>) si applica in due passate monodimensionali: m + n moltiplicazioni per pixel invece di m·n. I nuclei a scatola, gaussiani, Sobel, Prewitt e Scharr sono separabili; ad esempio un 15×15 passa da 225 a 30 operazioni.')),
        ('formula', MATH(F_, brace(K_, conv, I), eq(), F_, brace(K_), times(), F_, brace(I)),
         L('Teorema de convolución: en el dominio de la frecuencia (transformada de Fourier 𝓕), convolucionar es multiplicar. Con la FFT de Cooley y Tukey (1965), el coste ya casi no depende del tamaño del núcleo; OpenCV la usa automáticamente con núcleos de unos 11×11 o más. También explica los nombres: un filtro «paso bajo» deja pasar las frecuencias bajas (zonas suaves) y atenúa las altas (bordes, ruido); uno «paso alto» hace lo contrario.',
           'Convolution theorem: in the frequency domain (Fourier transform 𝓕), convolving is multiplying. With the FFT of Cooley and Tukey (1965), the cost hardly depends on the kernel size any more; OpenCV uses it automatically for kernels of about 11×11 or larger. It also explains the names: a "low-pass" filter lets low frequencies (smooth areas) through and attenuates high ones (edges, noise); a "high-pass" filter does the opposite.',
           'Teorema di convoluzione: nel dominio della frequenza (trasformata di Fourier 𝓕), convolvere è moltiplicare. Con la FFT di Cooley e Tukey (1965) il costo quasi non dipende più dalla dimensione del nucleo; OpenCV la usa automaticamente con nuclei di circa 11×11 o più. Spiega anche i nomi: un filtro «passa basso» lascia passare le frequenze basse (zone uniformi) e attenua le alte (bordi, rumore); un «passa alto» fa il contrario.')),
        ('text', L('<b>Historia.</b> La suma ponderada de valores desplazados aparece ya en trabajos de Euler y Laplace en el siglo XVIII; el nombre «convolución» (en alemán, <i>Faltung</i>) se generalizó en el siglo XX (Domínguez, 2015). En imágenes digitales se usó desde los primeros sistemas de los años sesenta, y el libro de Azriel Rosenfeld <i>Picture Processing by Computer</i> (1969) ya la trata como operación básica del procesamiento de imágenes.',
                   '<b>History.</b> The weighted sum of shifted values already appears in work by Euler and Laplace in the 18th century; the name "convolution" (German <i>Faltung</i>) became common in the 20th century (Domínguez, 2015). It was used on digital images from the first systems of the 1960s, and Azriel Rosenfeld\'s book <i>Picture Processing by Computer</i> (1969) already treats it as a basic image-processing operation.',
                   '<b>Storia.</b> La somma pesata di valori traslati compare già in lavori di Eulero e Laplace nel XVIII secolo; il nome «convoluzione» (in tedesco <i>Faltung</i>) si è diffuso nel XX secolo (Domínguez, 2015). Nelle immagini digitali si usa fin dai primi sistemi degli anni Sessanta, e il libro di Azriel Rosenfeld <i>Picture Processing by Computer</i> (1969) la tratta già come operazione di base dell\'elaborazione delle immagini.')),

        ('h', L('Núcleos de suavizado (paso bajo)', 'Smoothing kernels (low-pass)', 'Nuclei di smussamento (passa basso)')),
        ('formula', MATH(fr(n(1), n(9)), mat([[1, 1, 1], [1, 1, 1], [1, 1, 1]])),
         L('<b>Caja 3×3 y 5×5 (media).</b> Cada píxel pasa a ser la media de su vecindad. Reduce el ruido, pero en frecuencia su respuesta tiene lóbulos secundarios: deja pasar algunos detalles finos de forma irregular y puede crear pequeños artefactos en patrones repetitivos. Es el filtro más rápido.',
           '<b>Box 3×3 and 5×5 (mean).</b> Each pixel becomes the mean of its neighbourhood. It reduces noise, but its frequency response has side lobes: it lets some fine details through irregularly and can create small artefacts on repetitive patterns. It is the fastest filter.',
           '<b>Scatola 3×3 e 5×5 (media).</b> Ogni pixel diventa la media del suo intorno. Riduce il rumore, ma in frequenza la sua risposta ha lobi secondari: lascia passare alcuni dettagli fini in modo irregolare e può creare piccoli artefatti su motivi ripetitivi. È il filtro più veloce.')),
        ('formula', MATH(fr(n(1), n(16)), mat([[1, 2, 1], [2, 4, 2], [1, 2, 1]]), eq(), fr(n(1), n(16)), col(1, 2, 1), row(1, 2, 1)),
         L('<b>Gaussiano 3×3 y 5×5.</b> Pesos binomiales (fila del triángulo de Pascal 1 2 1, o 1 4 6 4 1 en el 5×5), que son la versión discreta de la campana de Gauss: su varianza por eje es σ² = 1/2 y σ² = 1. Pesa más el centro que los bordes, no tiene lóbulos secundarios y es separable. Es el suavizado de referencia, la base del «espacio de escalas» (Witkin, 1983; Koenderink, 1984) y el primer paso de casi todos los detectores de bordes.',
           '<b>Gaussian 3×3 and 5×5.</b> Binomial weights (Pascal\'s triangle row 1 2 1, or 1 4 6 4 1 in the 5×5), which are the discrete version of Gauss\'s bell curve: their variance per axis is σ² = 1/2 and σ² = 1. The centre weighs more than the edges, there are no side lobes and the kernel is separable. It is the reference smoothing, the basis of "scale space" (Witkin, 1983; Koenderink, 1984) and the first step of almost every edge detector.',
           '<b>Gaussiano 3×3 e 5×5.</b> Pesi binomiali (riga del triangolo di Tartaglia 1 2 1, o 1 4 6 4 1 nel 5×5), che sono la versione discreta della campana di Gauss: la varianza per asse è σ² = 1/2 e σ² = 1. Il centro pesa più dei bordi, non ci sono lobi secondari e il nucleo è separabile. È lo smussamento di riferimento, la base dello «spazio delle scale» (Witkin, 1983; Koenderink, 1984) e il primo passo di quasi tutti i rilevatori di bordi.')),
        ('formula', MATH(fr(n(1), n(5)), mat([[1, 0, 0, 0, 0], [0, 1, 0, 0, 0], [0, 0, 1, 0, 0], [0, 0, 0, 1, 0], [0, 0, 0, 0, 1]])),
         L('<b>Desenfoque de movimiento (diagonal).</b> Media a lo largo de una línea: simula una cámara que se movió 5 píxeles en diagonal durante la exposición. En óptica este núcleo se llama función de dispersión de punto (PSF); conocerla permite intentar deshacer el desenfoque con deconvolución, por ejemplo con el filtro de Wiener (1949). Para otra dirección, mueva los unos a otra recta.',
           '<b>Motion blur (diagonal).</b> A mean along a line: it simulates a camera that moved 5 pixels diagonally during the exposure. In optics this kernel is called the point spread function (PSF); knowing it makes it possible to try to undo the blur by deconvolution, for example with the Wiener filter (1949). For another direction, move the ones to another line.',
           '<b>Sfocatura di movimento (diagonale).</b> Media lungo una linea: simula una fotocamera che si è mossa di 5 pixel in diagonale durante l\'esposizione. In ottica questo nucleo si chiama funzione di diffusione del punto (PSF); conoscerla permette di provare ad annullare la sfocatura con la deconvoluzione, ad esempio con il filtro di Wiener (1949). Per un\'altra direzione, sposti gli uni su un\'altra retta.')),

        ('h', L('Núcleos de realce (nitidez)', 'Sharpening kernels', 'Nuclei di nitidezza')),
        ('formula', MATH(Ip, eq(), I, o('+'), lam, par(I, o('−'), G_, conv, I), eq(), par(par(n(1), o('+'), lam), delta, o('−'), lam, G_), conv, I),
         L('<b>Máscara de desenfoque (unsharp mask).</b> Se resta a la imagen una versión desenfocada de sí misma (G, gaussiano) para aislar los detalles, y se suman de nuevo amplificados por λ. El núcleo «Máscara de desenfoque 5×5» usa λ = 1 y el gaussiano 5×5: 2δ − G, que da 476/256 en el centro. δ es el impulso unidad (el núcleo identidad). <b>Historia:</b> la técnica nació en el cuarto oscuro, superponiendo al negativo una copia desenfocada en positivo; William Schreiber la llevó a la imagen digital en 1970 para mejorar fotos transmitidas por cable (<i>wirephoto</i>). Es el «enfoque» de casi todos los editores.',
           '<b>Unsharp mask.</b> A blurred version of the image (G, Gaussian) is subtracted from it to isolate the details, which are added back amplified by λ. The "Unsharp mask 5×5" kernel uses λ = 1 and the 5×5 Gaussian: 2δ − G, which gives 476/256 in the centre. δ is the unit impulse (the identity kernel). <b>History:</b> the technique was born in the darkroom, by laying a blurred positive copy over the negative; William Schreiber brought it to digital images in 1970 to improve photographs transmitted by wire (<i>wirephoto</i>). It is the "sharpen" of almost every editor.',
           '<b>Maschera di contrasto (unsharp mask).</b> All\'immagine si sottrae una sua versione sfocata (G, gaussiana) per isolare i dettagli, che si sommano di nuovo amplificati da λ. Il nucleo «Maschera di contrasto 5×5» usa λ = 1 e il gaussiano 5×5: 2δ − G, che dà 476/256 al centro. δ è l\'impulso unitario (il nucleo identità). <b>Storia:</b> la tecnica è nata in camera oscura, sovrapponendo al negativo una copia positiva sfocata; William Schreiber la portò all\'immagine digitale nel 1970 per migliorare le foto trasmesse via cavo (<i>wirephoto</i>). È la «nitidezza» di quasi tutti gli editor.')),
        ('formula', MATH(delta, o('−'), sub(i('L'), n(4)), eq(), mat([[0, -1, 0], [-1, 5, -1], [0, -1, 0]]), comma(), sp_('1em'),
                         delta, o('−'), sub(i('L'), n(8)), eq(), mat([[-1, -1, -1], [-1, 9, -1], [-1, -1, -1]])),
         L('<b>Enfocar y enfocar (fuerte).</b> La misma idea con el Laplaciano (L<sub>4</sub> o L<sub>8</sub>, abajo) en lugar de G: restar la segunda derivada acentúa las transiciones. La suma es 1, así que el brillo medio no cambia; la versión fuerte, con las diagonales, realza más y también amplifica más el ruido.',
           '<b>Sharpen and sharpen (strong).</b> The same idea with the Laplacian (L<sub>4</sub> or L<sub>8</sub>, below) instead of G: subtracting the second derivative accentuates transitions. The sum is 1, so the mean brightness does not change; the strong version, with the diagonals, sharpens more and also amplifies noise more.',
           '<b>Nitidezza e nitidezza (forte).</b> La stessa idea con il Laplaciano (L<sub>4</sub> o L<sub>8</sub>, più sotto) al posto di G: sottrarre la derivata seconda accentua le transizioni. La somma è 1, quindi la luminosità media non cambia; la versione forte, con le diagonali, aumenta di più la nitidezza e amplifica di più anche il rumore.')),

        ('h', L('Segunda derivada: el Laplaciano', 'Second derivative: the Laplacian', 'Derivata seconda: il Laplaciano')),
        ('formula', MATH(nabla2, I, eq(), d2(I, 'x'), o('+'), d2(I, 'y'), sp_('0.6em'), o('≈'), sp_('0.6em'),
                         Ixy(m(x, o('+'), n(1))), o('+'), Ixy(m(x, o('−'), n(1))), o('+'), Ixy(None, m(y, o('+'), n(1))), o('+'), Ixy(None, m(y, o('−'), n(1))), o('−'), n(4), Ixy()),
         L('El operador de Laplace (Pierre-Simon Laplace, siglo XVIII) suma las segundas derivadas. Con diferencias finitas resulta el núcleo L<sub>4</sub>; L<sub>8</sub> incluye también las diagonales y responde casi igual en todas las direcciones. Vale 0 en zonas uniformes o con un degradado lineal, y cambia de signo justo en los bordes: Marr y Hildreth (1980) propusieron buscar esos cruces por cero después de un suavizado gaussiano.',
           'Laplace\'s operator (Pierre-Simon Laplace, 18th century) adds the second derivatives. Finite differences give the L<sub>4</sub> kernel; L<sub>8</sub> also includes the diagonals and responds almost equally in every direction. It is 0 on uniform areas or linear gradients, and it changes sign right at the edges: Marr and Hildreth (1980) proposed looking for these zero crossings after a Gaussian smoothing.',
           'L\'operatore di Laplace (Pierre-Simon Laplace, XVIII secolo) somma le derivate seconde. Con le differenze finite si ottiene il nucleo L<sub>4</sub>; L<sub>8</sub> include anche le diagonali e risponde quasi allo stesso modo in tutte le direzioni. Vale 0 nelle zone uniformi o con un gradiente lineare e cambia segno proprio sui bordi: Marr e Hildreth (1980) proposero di cercare questi passaggi per lo zero dopo uno smussamento gaussiano.')),
        ('formula', MATH(sub(i('L'), n(4)), eq(), mat([[0, 1, 0], [1, -4, 1], [0, 1, 0]]), comma(), sp_('1em'),
                         sub(i('L'), n(8)), eq(), mat([[1, 1, 1], [1, -8, 1], [1, 1, 1]])),
         L('<b>Laplaciano (4 y 8 vecinos) y Detección de bordes (contorno).</b> El contorno es −L<sub>8</sub>: bordes claros sobre fondo negro. Como la suma es 0, el resultado tiene valores negativos: use «Valor absoluto» para ver todos los bordes o un desplazamiento del 50 % para ver los dos signos sobre gris.',
           '<b>Laplacian (4 and 8 neighbours) and Edge detection (outline).</b> The outline is −L<sub>8</sub>: bright edges on a black background. Since the sum is 0, the result has negative values: use "Absolute value" to see every edge, or a 50 % offset to see both signs on grey.',
           '<b>Laplaciano (4 e 8 vicini) e Rilevamento dei bordi (contorno).</b> Il contorno è −L<sub>8</sub>: bordi chiari su sfondo nero. Poiché la somma è 0, il risultato ha valori negativi: usi «Valore assoluto» per vedere tutti i bordi o uno spostamento del 50 % per vedere i due segni sul grigio.')),

        ('h', L('Primera derivada: el gradiente', 'First derivative: the gradient', 'Derivata prima: il gradiente')),
        ('formula', MATH(ddx(I), o('≈'), fr(m(Ixy(m(x, o('+'), n(1))), o('−'), Ixy(m(x, o('−'), n(1)))), n(2)), sp_('0.6em'), o('→'), sp_('0.6em'), row(-1, 0, 1), comma(), sp_('1.5em'),
                         norm(o('∇'), I), eq(), sqrt(m(sup(sub(G_, i('x')), n(2)), o('+'), sup(sub(G_, i('y')), n(2))))),
         L('La derivada horizontal por diferencias centrales es la fila [−1 0 1]: es grande donde la intensidad cambia de izquierda a derecha, es decir, en los bordes verticales. Sola es muy sensible al ruido, por eso los operadores clásicos la combinan con un suavizado en la dirección perpendicular. La magnitud del gradiente combina las dos direcciones: aplique X e Y por separado (con «Valor absoluto») para verlas.',
           'The horizontal derivative by central differences is the row [−1 0 1]: it is large where the intensity changes from left to right, that is, on vertical edges. On its own it is very sensitive to noise, so the classic operators combine it with smoothing in the perpendicular direction. The gradient magnitude combines both directions: apply X and Y separately (with "Absolute value") to see them.',
           'La derivata orizzontale per differenze centrali è la riga [−1 0 1]: è grande dove l\'intensità cambia da sinistra a destra, cioè sui bordi verticali. Da sola è molto sensibile al rumore, perciò gli operatori classici la combinano con uno smussamento nella direzione perpendicolare. La magnitudine del gradiente combina le due direzioni: applichi X e Y separatamente (con «Valore assoluto») per vederle.')),
        ('formula', MATH(sub(i('K'), t('Prewitt x')), eq(), col(1, 1, 1), row(-1, 0, 1), eq(), mat([[-1, 0, 1], [-1, 0, 1], [-1, 0, 1]])),
         L('<b>Prewitt X e Y.</b> Derivada por un suavizado de caja de 3 filas. Judith Prewitt, pionera del análisis de imágenes biomédicas, lo publicó en 1970 en <i>Picture Processing and Psychopictorics</i>. Antes, Lawrence Roberts (1963) había usado diferencias diagonales de 2×2 para reconocer objetos tridimensionales.',
           '<b>Prewitt X and Y.</b> A derivative times a 3-row box smoothing. Judith Prewitt, a pioneer of biomedical image analysis, published it in 1970 in <i>Picture Processing and Psychopictorics</i>. Earlier, Lawrence Roberts (1963) had used 2×2 diagonal differences to recognise three-dimensional objects.',
           '<b>Prewitt X e Y.</b> Derivata per uno smussamento a scatola di 3 righe. Judith Prewitt, pioniera dell\'analisi delle immagini biomediche, lo pubblicò nel 1970 in <i>Picture Processing and Psychopictorics</i>. In precedenza Lawrence Roberts (1963) aveva usato differenze diagonali 2×2 per riconoscere oggetti tridimensionali.')),
        ('formula', MATH(sub(i('K'), t('Sobel x')), eq(), col(1, 2, 1), row(-1, 0, 1), eq(), mat([[-1, 0, 1], [-2, 0, 2], [-1, 0, 1]])),
         L('<b>Sobel X e Y.</b> Derivada por un suavizado binomial [1 2 1]: la fila central pesa el doble, y la respuesta depende menos de la orientación del borde que con Prewitt. Irwin Sobel y Gary Feldman lo presentaron en el Proyecto de Inteligencia Artificial de Stanford en 1968; se difundió con el libro de Duda y Hart (1973) y hoy es el detector de bordes más conocido, también dentro de Canny.',
           '<b>Sobel X and Y.</b> A derivative times a binomial [1 2 1] smoothing: the centre row weighs double, and the response depends less on the edge orientation than with Prewitt. Irwin Sobel and Gary Feldman presented it at the Stanford Artificial Intelligence Project in 1968; it spread through the book by Duda and Hart (1973) and is today the best-known edge detector, also inside Canny.',
           '<b>Sobel X e Y.</b> Derivata per uno smussamento binomiale [1 2 1]: la riga centrale pesa il doppio e la risposta dipende meno dall\'orientamento del bordo rispetto a Prewitt. Irwin Sobel e Gary Feldman lo presentarono allo Stanford Artificial Intelligence Project nel 1968; si diffuse con il libro di Duda e Hart (1973) ed è oggi il rilevatore di bordi più noto, anche all\'interno di Canny.')),
        ('formula', MATH(sub(i('K'), t('Scharr x')), eq(), col(3, 10, 3), row(-1, 0, 1), eq(), mat([[-3, 0, 3], [-10, 0, 10], [-3, 0, 3]])),
         L('<b>Scharr X e Y.</b> Mismo esquema, con pesos 3 10 3 optimizados para que la dirección del gradiente sea lo más exacta posible en cualquier ángulo. Los propuso Hanno Scharr en su tesis doctoral en Heidelberg (2000), dentro del trabajo de Bernd Jähne sobre diseño óptimo de filtros. Es la mejor opción cuando importa la orientación de los bordes.',
           '<b>Scharr X and Y.</b> The same scheme, with weights 3 10 3 optimised so that the gradient direction is as accurate as possible at any angle. Hanno Scharr proposed them in his doctoral thesis in Heidelberg (2000), as part of Bernd Jähne\'s work on optimal filter design. It is the best choice when the edge orientation matters.',
           '<b>Scharr X e Y.</b> Lo stesso schema, con pesi 3 10 3 ottimizzati perché la direzione del gradiente sia il più esatta possibile a qualsiasi angolo. Li propose Hanno Scharr nella sua tesi di dottorato a Heidelberg (2000), nell\'ambito del lavoro di Bernd Jähne sulla progettazione ottimale dei filtri. È la scelta migliore quando conta l\'orientamento dei bordi.')),
        ('text', L('Las versiones Y de los tres operadores son las traspuestas de las X. Con «Rotar el núcleo 180°» cambia el signo del resultado, no la intensidad del borde.',
                   'The Y versions of the three operators are the transposes of the X ones. "Rotate kernel 180°" changes the sign of the result, not the edge strength.',
                   'Le versioni Y dei tre operatori sono le trasposte delle X. «Ruota il nucleo di 180°» cambia il segno del risultato, non l\'intensità del bordo.')),

        ('h', L('Efectos', 'Effects', 'Effetti')),
        ('formula', MATH(mat([[-2, -1, 0], [-1, 1, 1], [0, 1, 2]]), eq(), delta, o('+'), mat([[-2, -1, 0], [-1, 0, 1], [0, 1, 2]])),
         L('<b>Relieve (emboss).</b> La imagen original (δ) más una derivada en diagonal: los bordes que miran hacia la esquina inferior derecha se aclaran y los opuestos se oscurecen, como si una luz rasante iluminara un grabado. La suma es 1, así que no hace falta desplazamiento; con el centro en 0 y un desplazamiento del 50 % se obtiene el clásico relieve gris.',
           '<b>Emboss.</b> The original image (δ) plus a diagonal derivative: edges facing the bottom-right corner get lighter and the opposite ones darker, as if a raking light lit an engraving. The sum is 1, so no offset is needed; with the centre at 0 and a 50 % offset you get the classic grey emboss.',
           '<b>Rilievo (emboss).</b> L\'immagine originale (δ) più una derivata in diagonale: i bordi rivolti verso l\'angolo in basso a destra si schiariscono e quelli opposti si scuriscono, come se una luce radente illuminasse un\'incisione. La somma è 1, quindi non serve uno spostamento; con il centro a 0 e uno spostamento del 50 % si ottiene il classico rilievo grigio.')),
        ('formula', MATH(delta, eq(), mat([[0, 0, 0], [0, 1, 0], [0, 0, 0]])),
         L('<b>Identidad.</b> Deja la imagen igual. Es el punto de partida para escribir un núcleo propio: por ejemplo, poner el 1 en otra casilla desplaza la imagen un píxel. Para explorar núcleos de forma visual, vea la página interactiva de Victor Powell en las referencias.',
           '<b>Identity.</b> Leaves the image unchanged. It is the starting point to write your own kernel: putting the 1 in another cell, for example, shifts the image by one pixel. To explore kernels visually, see Victor Powell\'s interactive page in the references.',
           '<b>Identità.</b> Lascia l\'immagine invariata. È il punto di partenza per scrivere un nucleo proprio: ad esempio, mettere l\'1 in un\'altra casella sposta l\'immagine di un pixel. Per esplorare i nuclei in modo visivo, veda la pagina interattiva di Victor Powell nei riferimenti.')),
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
    'note': L('Los filtros de suavizado, enfoque y bordes del menú Filtros son casos particulares de esta operación con núcleos elegidos (o, como el gaussiano, calculados) por OpenCV.',
              'The smoothing, sharpening and edge filters of the Filters menu are particular cases of this operation with kernels chosen (or, like the Gaussian, computed) by OpenCV.',
              'I filtri di smussamento, nitidezza e bordi del menu Filtri sono casi particolari di questa operazione con nuclei scelti (o, come il gaussiano, calcolati) da OpenCV.'),
    'see': ['filter.gaussian', 'filter.box', 'filter.sharpen', 'filter.canny'],
    'refs': ['dominguez', 'rosenfeld', 'cooley', 'ocv_filter2d', 'gonzalez', 'szeliski', 'gauss', 'witkin', 'koenderink',
             'wiener', 'schreiber', 'marr', 'roberts', 'prewitt', 'sobel', 'scharr', 'jahne', 'powell'],
}
