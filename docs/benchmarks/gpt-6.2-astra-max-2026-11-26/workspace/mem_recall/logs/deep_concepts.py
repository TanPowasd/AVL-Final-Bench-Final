COMPUTING_TOPICS = """
neural network|deep learning|backpropagation|feedforward|multilayer perceptron|neural representation
convolutional|convolution network|convnet|feature maps|cnn
recurrent|sequence model|long short term|lstm|hidden state|gated recurrent
reinforcement learning|reward function|policy gradient|markov decision|q learning
support vector|kernel method|svm|maximum margin|kernel machine
logistic regression|linear model|generalized linear|maximum likelihood
gaussian process|bayesian inference|posterior distribution|bayesian optimization
graphical model|conditional random field|markov random field|belief propagation
monte carlo|importance sampling|markov chain|metropolis|particle filter
dimensionality reduction|principal component|low dimensional|manifold learning|eigenvector
matrix factorization|low rank|singular value|matrix completion
compressed sensing|sparse recovery|sparse representation|dictionary learning
online learning|regret bound|adversarial bandit|multi armed bandit
stochastic gradient|gradient descent|convex optimization|convergence rate
ensemble|random forest|decision tree|boosting
categorization|classification|classifier|discriminative model|supervised learning
cluster analysis|clustering|unsupervised learning|partitioning|k means
anomaly detection|outlier|abnormal behavior|novelty detection
transfer learning|domain adaptation|cross domain|source domain|target domain
adversarial example|robust learning|adversarial training
natural language processing|nlp|language modeling|computational linguistics
word representation|word embedding|distributional semantics|word vector|semantic similarity
sentiment analysis|polarity|opinion mining|subjectivity|sentiment classification
machine translation|cross lingual|bilingual|parallel corpus|translation model
topic model|topic modeling|latent dirichlet|latent semantic
information retrieval|relevance feedback|ranking model|search engine|document retrieval
document classification|text categorization|text classification|text mining
named entity|entity recognition|entity linking|information extraction
ontology|knowledge graph|semantic web|linked data|description logic
summarization|summary generation|extractive summary|text summarization
question answering|answer selection|reading comprehension
computational vision|computer vision|image processing|visual recognition
object detection|object recognition|bounding box|object proposal|pedestrian detection
image segmentation|semantic segmentation|pixel classification|region segmentation
image matching|local descriptor|interest point|feature descriptor|feature matching
texture|histogram|local binary pattern|texture classification
image retrieval|visual search|nearest neighbor search|image indexing
video analysis|action recognition|motion recognition|activity recognition
optical flow|visual tracking|motion estimation|object tracking
structure from motion|stereo vision|depth estimation|3d reconstruction
speech recognition|acoustic model|speech processing|spoken language
signal processing|fourier transform|wavelet|spectral analysis
complex network|social network|community detection|network topology
graph mining|subgraph|graph matching|graph structure|network motif
recommendation|recommender|collaborative filtering|user preference
information diffusion|viral marketing|influence maximization|social influence
data stream|streaming algorithm|stream processing|sketching
database query|query optimization|relational database|query execution
distributed computing|distributed system|cloud computing|parallel processing
resource allocation|job scheduling|load balancing|task scheduling
mobile computing|mobile device|smartphone|mobile application
sensor network|wireless sensor|internet of things|ubiquitous computing
wireless communication|wireless network|channel capacity|cellular network
routing protocol|packet forwarding|network routing|congestion control
cryptography|cryptographic|encryption|cipher|public key
access control|authorization|authentication|identity management
network security|intrusion detection|malware|security protocol
privacy preserving|differential privacy|anonymization|privacy protection
software testing|fault localization|test case|program analysis|software defect
formal verification|model checking|temporal logic|formal specification
human computer interaction|user interface|usability|user experience
robotics|robot navigation|motion planning|autonomous robot|robot control
unmanned aerial|quadrotor|uav|aerial vehicle|flight control
vehicle routing|path planning|trajectory planning|shortest path
medical imaging|image registration|magnetic resonance|computed tomography
bioinformatics|sequence alignment|gene expression|genomic sequence
""".strip().splitlines()


class ConceptIndex:
    """Match a query and a scientific abstract through equivalent subject terms."""
    def __init__(self,bank):
        self.triggers=defaultdict(list)
        self.width=set()
        for topic,line in enumerate(COMPUTING_TOPICS):
            for phrase in line.split("|"):
                key=tuple(english(phrase))
                self.triggers[key].append(topic)
                self.width.add(len(key))
        self.post=defaultdict(list)
        for i,body in enumerate(bank.body):
            full=self.match(body)
            title=self.match(bank.titles[i])
            for topic,count in full.items():
                strength=min(1.8,math.log1p(count+.7*title[topic]))
                self.post[topic].append((i,strength))

    def match(self,text):
        words=english(text)
        out=Counter()
        for size in self.width:
            for i in range(len(words)-size+1):
                for topic in self.triggers.get(tuple(words[i:i+size]),()):
                    out[topic]+=.6+.4*size
        return out

    def score(self,bank,q):
        scores=[0.0]*bank.n
        for t,qf in self.match(q).items():
            post=self.post[t]
            w=math.log((bank.n+1)/(len(post)+.5))*math.log1p(qf)
            for i,v in post: scores[i]+=v*w
        return scores


