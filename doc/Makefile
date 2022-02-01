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

exTransparentsULille.pdf : ../tex/ulille-beamer.sty
exLettreULille.pdf : ../tex/ulille-lettre.sty
exRapportULille.pdf : ../tex/ulille-rapport.sty
