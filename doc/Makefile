LATEXMK = latexmk -lualatex

all: exPrezULille.pdf exRapportULille.pdf exLettreULille.pdf

dist:
	$(MAKE) all
	$(MAKE) clean
	-rm ../../ULille-latex.zip
	cd ../..; zip -r ULille-latex.zip ULille

clean:
	-$(LATEXMK) -c
	-rm *.tns *.nav *.snm *~ *.synctex.gz

realclean:
	-$(LATEXMK) -C
	-rm *.tns *.nav *.snm *~ *.synctex.gz

%.pdf : %.tex
	$(LATEXMK) $<

exTransparentsULille.tex : ../tex/ulille-beamer.sty
exLettreULille.tex : ../tex/ulille-lettre.sty
exRapportULille.tex : ../tex/ulille-rapport.sty
