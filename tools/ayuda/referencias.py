"""Referencias bibliográficas de las páginas de la guía (ayuda del programa y sitio web).

Cada página puede tener 'refs': [claves de BIB]. Los títulos se dejan en su idioma original.
Solo obras publicadas o páginas oficiales; las fechas de los hechos históricos se citan
desde estas fuentes.
"""

BIB = {
    # --- Convolución, historia y teoría general
    'dominguez': ('A. Domínguez. "A history of the convolution operation." <i>IEEE Pulse</i>, 6(1):38–49, 2015.', None),
    'rosenfeld': ('A. Rosenfeld. <i>Picture Processing by Computer</i>. Academic Press, 1969.', None),
    'cooley': ('J. W. Cooley, J. W. Tukey. "An algorithm for the machine calculation of complex Fourier series." <i>Mathematics of Computation</i>, 19(90):297–301, 1965.', None),
    'gonzalez': ('R. C. Gonzalez, R. E. Woods. <i>Digital Image Processing</i>, 4th ed. Pearson, 2018.', None),
    'szeliski': ('R. Szeliski. <i>Computer Vision: Algorithms and Applications</i>, 2nd ed. Springer, 2022.', 'https://szeliski.org/Book/'),
    'ocv_filter2d': ('OpenCV documentation — filter2D (correlation, borders and the DFT-based algorithm for large kernels).',
                     'https://docs.opencv.org/4.x/d4/d86/group__imgproc__filter.html'),
    'powell': ('V. Powell. "Image Kernels — Explained Visually." Setosa, 2015 (interactive).', 'https://setosa.io/ev/image-kernels/'),
    # --- Suavizado
    'gauss': ('C. F. Gauss. <i>Theoria motus corporum coelestium in sectionibus conicis solem ambientium</i>. Hamburg, 1809.', None),
    'witkin': ('A. P. Witkin. "Scale-space filtering." <i>Proceedings of the 8th International Joint Conference on Artificial Intelligence (IJCAI)</i>, pp. 1019–1022, 1983.', None),
    'koenderink': ('J. J. Koenderink. "The structure of images." <i>Biological Cybernetics</i>, 50(5):363–370, 1984.', None),
    'wiener': ('N. Wiener. <i>Extrapolation, Interpolation, and Smoothing of Stationary Time Series</i>. MIT Press, 1949.', None),
    # --- Realce
    'schreiber': ('W. F. Schreiber. "Wirephoto quality improvement by unsharp masking." <i>Pattern Recognition</i>, 2(2):117–121, 1970.', None),
    # --- Derivadas
    'roberts': ('L. G. Roberts. <i>Machine Perception of Three-Dimensional Solids</i>. PhD thesis, Massachusetts Institute of Technology, 1963.', None),
    'prewitt': ('J. M. S. Prewitt. "Object enhancement and extraction." In B. S. Lipkin, A. Rosenfeld (eds.), <i>Picture Processing and Psychopictorics</i>, pp. 75–149. Academic Press, 1970.', None),
    'sobel': ('I. Sobel, G. Feldman. "A 3×3 isotropic gradient operator for image processing." Talk at the Stanford Artificial Intelligence Project, 1968; first described in print in R. O. Duda, P. E. Hart, <i>Pattern Classification and Scene Analysis</i>, Wiley, 1973.', None),
    'scharr': ('H. Scharr. <i>Optimale Operatoren in der Digitalen Bildverarbeitung</i>. Dissertation, Universität Heidelberg, 2000.', None),
    'jahne': ('B. Jähne, H. Scharr, S. Körkel. "Principles of filter design." In B. Jähne, H. Haußecker, P. Geißler (eds.), <i>Handbook of Computer Vision and Applications</i>, vol. 2, pp. 125–151. Academic Press, 1999.', None),
    'marr': ('D. Marr, E. Hildreth. "Theory of edge detection." <i>Proceedings of the Royal Society of London B</i>, 207(1167):187–217, 1980.', None),
    # --- Umbral
    'otsu': ('N. Otsu. "A threshold selection method from gray-level histograms." <i>IEEE Transactions on Systems, Man, and Cybernetics</i>, 9(1):62–66, 1979.', None),
    'chow': ('C. K. Chow, T. Kaneko. "Automatic boundary detection of the left ventricle from cineangiograms." <i>Computers and Biomedical Research</i>, 5(4):388–410, 1972.', None),
    'niblack': ('W. Niblack. <i>An Introduction to Digital Image Processing</i>. Prentice-Hall, 1986.', None),
    'wellner': ('P. D. Wellner. "Adaptive thresholding for the DigitalDesk." Technical Report EPC-1993-110, Rank Xerox Research Centre, Cambridge, 1993.', None),
    'sauvola': ('J. Sauvola, M. Pietikäinen. "Adaptive document image binarization." <i>Pattern Recognition</i>, 33(2):225–236, 2000.', None),
    'crow': ('F. C. Crow. "Summed-area tables for texture mapping." <i>Computer Graphics (Proceedings of SIGGRAPH \'84)</i>, 18(3):207–212, 1984.', None),
    'bradley': ('D. Bradley, G. Roth. "Adaptive thresholding using the integral image." <i>Journal of Graphics Tools</i>, 12(2):13–21, 2007.', None),
    'ocv_threshold': ('OpenCV documentation — threshold and adaptiveThreshold.', 'https://docs.opencv.org/4.x/d7/d1b/group__imgproc__misc.html'),
    # --- Histograma y color
    'pearson': ('K. Pearson. "Contributions to the mathematical theory of evolution. II. Skew variation in homogeneous material." <i>Philosophical Transactions of the Royal Society of London A</i>, 186:343–414, 1895.', None),
    'maxwell': ('J. C. Maxwell. "On the theory of three primary colours." <i>Proceedings of the Royal Institution of Great Britain</i>, 3:370–374, 1861.', None),
    'prokudin': ('Library of Congress — Prokudin-Gorskii Photograph Collection (color separations, 1905–1915).', 'https://www.loc.gov/pictures/collection/prok/'),
    'buchsbaum': ('G. Buchsbaum. "A spatial processor model for object colour perception." <i>Journal of the Franklin Institute</i>, 310(1):1–26, 1980.', None),
    'srgb': ('IEC 61966-2-1:1999. <i>Multimedia systems and equipment — Colour measurement and management — Part 2-1: Default RGB colour space — sRGB</i>.', None),
}
