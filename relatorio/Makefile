# gera relatorio.pdf (duas passadas para as referências)
relatorio.pdf: relatorio.tex figuras/*.png
	pdflatex -interaction=nonstopmode -halt-on-error relatorio.tex
	pdflatex -interaction=nonstopmode -halt-on-error relatorio.tex

clean:
	rm -f *.aux *.log *.out *.toc

.PHONY: clean
