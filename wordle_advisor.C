/*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*
 * wordle.C -
 *     
\*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*=*/

#include  <stdlib.h>
#include  <stdio.h>
#include  <assert.h>
#include  <string.h>

#include  <algorithm>
#include  <fstream>
#include  <iostream>
#include  <string>
#include  <vector>


using namespace std;

/*--- Constants ---*/
#define  VERSION  "0.2"

/*--- Start of Code ---*/

void  toUpperCase( const string  & s, string & o )
{
    o.resize(s.size());

    std::transform( s.begin(), s.end(), o.begin(), ::toupper);
}


/////////////////////////////////////////////////
class  Dictionary
{
    vector<string>  words;
public:
    void   read( const char   * fl );
    unsigned  size() { return words.size(); }
    const string  & word( int  pos ) const;
};

const string  & Dictionary::word( int  id ) const
{
    assert( ( id >= 0 )  &&  ( id < (int)words.size() ) );
    return words[ id ];
}
    

char* strdupup(const char  * _str) {
    // 1. Handle null input
    if (_str == NULL) {
        return NULL;
    }
    char * str = strdup( _str );

    if (str == NULL) {
        fprintf(stderr, "Memory allocation failed.\n");
        return NULL;
    }
    size_t len = strlen(str);

    // 5. Copy and transform characters
    for (size_t i = 0; i < len; ++i) {
        // Use (unsigned char) for safe promotion to int for toupper
        str[i] = (char)toupper((unsigned char)str[i]);
    }

    return str;
}

    

void   Dictionary::read( const char   * fl )
{
  string  line;

  ifstream  myfile( fl );

  if ( ! myfile.is_open()) {
      fprintf( stderr, "Unable to open file: [%s]\n", fl );
      exit( -1 );
  }

  string  oline;
  while ( getline (myfile,line) ) { 
      toUpperCase( line, oline );
      words.push_back( oline );
  }

  myfile.close();
}


/////////////////////////////////////////////////////////////////////////
// Pattern is a string, where each letter might be prefixed with one
// of the three characters:
//    -c   The letter c does not appear in the desired word.
//    +c   The letter c appears in the desired word, but not in this
//         location
//    @c   The letter c appears in the string in this location.
/////////////////////////////////////////////////////////////////////////

void   pattern_usage()
{
    cout << "Pattern is a string, where each letter must be prefixed with\n"
        " one of the three characters:\n"
        "    -c   The letter c does not appear in the desired word.\n"
        "    +c   The letter c appears in the desired word, but not in this"
        " location\n"
        "    @c   The letter c appears in the string in this location..\n"
        "\n"
        "Examples:\n"
        "@A+B-O+D-E     The desired word starts with an A, contains B "
        " somewhere, etc...\n"
        "\n";
    exit( -1 );
}

void  usage()
{
    cout << "Wordle advisor " << VERSION
         << ", 01/08/2022, by Sariel Har-Peled\n\n"
         << "\t./wordle_advisor  [pattern1] [pattern2]...\n\n";
    pattern_usage();
}


void   Error( const char  * msg )
{
    fprintf( stderr, "%s\n", msg );
    exit( -1 );
}


void   pattern_check( string  & pattern )
{
    if  ( pattern.length() == 0 )
        Error( "Error: Empty pattern!" );
    
    if  ( ( pattern.length() % 2) != 0 )
        Error( "Pattern must have even length" );

    for  ( auto i = 0; i < (int)pattern.length(); i += 2 ) {
        char  c = pattern[ i ];
        if  ( ( c != '-' )  &&  ( c != '+' )  &&  ( c != '@' ) ) {
            fprintf( stderr, "The pattern [%s] is invalid!\n"
                     "Letter at location %d should be either -/+/@\n",
                     pattern.c_str(), 2*i + 1 );
            exit( -1 );
        }
    }    
}


bool  is_no_repeated_letter( const  string  & s )
{
    int  len = (int)s.length();
    
    for  ( int  i = len -1; i > 0; i-- )
        for  ( int  j = i-1; j >= 0; j-- )
            if  ( s[ i ] == s[j ] )
                return  false;

    return  true;        
}

                      
bool   is_contains( const string  & word, const char  c )
{
    for  ( auto  cs : word ) 
        if  ( cs == c )
            return  true;

    return  false;
}


bool   is_pattern_match( const string   & pattern, const string  & word )
{
    for  ( unsigned i = 0; i < pattern.length(); i += 2 ) {
        unsigned int  loc = i / 2;
        char  cmd = pattern[ i ];
        char  c = pattern[i + 1 ];

        if  ( cmd == '@' )  {
            if  ( loc >= word.length() ) 
                return  false;
            if  ( word[ loc ] != c ) 
                return  false;
            continue;
        }
        if  ( cmd == '+' ) {
            if  ( ! is_contains( word, c ) )                
                return  false;
            if  ( loc >= word.length() )
                continue;
            if  ( word[ loc ] == c )
                return  false;
            continue;
        }
        assert( cmd == '-' );
        
        if  ( is_contains( word, c ) )                
            return  false;        
    }

    return  true;    
}



/////////////////////////////////////////////////////////////////////////

class   FrquencyTable
{
    vector<int>  freq;

public:
    FrquencyTable() {
        freq.resize( 'Z' - 'A' + 1 );
        for  ( auto  & en : freq )
            en = 0;
    }
    
    void  count( const string  & s )
    {
        for  ( char  c : s ) {
            if  ( ( c < 'A' )  ||  ( c > 'Z' ) )
                continue;
            freq[ (int)(c - 'A') ]++;
        }
    }

    int  get_score( const string  & s ) {
        int  sc = 0;

        for  ( int  i = 0; i < (int)s.length(); i++ ) {
            char  c = s[i];
            bool  f_before = false;
            for  ( int  j = 0; j < i; j++ )
                if  ( s[j] == c ) {
                    f_before = true;
                    //f_before = false;
                }
            if  ( f_before )
                sc -= freq[ (int)(c - 'A') ];
            else
                sc += 4 * freq[ (int)(c - 'A') ];
                //                continue;
            //            sc += freq[ (int)(c - 'A') ];
        }
        //for  ( int  i = 0; i < (int)s.length(); i++ ) {
                                      
        return  sc;        
    }    
};

/////////////////////////////////////////////////////////////////////////

string   get_pattern( const string  & word,
                       const string  & guess )
{
    assert( word.length()  == guess.length() );
    string  out;
    
    for  ( int  i = 0; i < (int)word.length(); i++ ) {
        if  ( word[ i ] == guess[ i ] ) {
            out.push_back( '@' );
            out.push_back( guess[ i ] );
            continue;
        }
        if  ( is_contains( word, guess[ i ] ) ) {
            out.push_back( '+' );
            out.push_back( guess[ i ] );
            continue;
        }
        out.push_back( '-' );
        out.push_back( guess[ i ] );
    }

    return  out;
}


/////////////////////////////////////////////////////////////////////////

class  WLWord
{
    int  id;
    int  score;

public:
    WLWord() {
        id = -1;
        score = 0;
    }

    WLWord( int  _id ) {
        id = _id;
        score = 0;
    }

    int   get_id() const { return  id; }
    void  set_score( int  _score )  { score = _score; }
    int   get_score() const { return  score; }
};

struct WLWord_decreasing
{
    inline bool operator() (const WLWord& wa, const WLWord& wb )
    {
        return  wa.get_score() > wb.get_score();
    }
};

class  WordList
{
private:
    Dictionary  & dict;
    vector<WLWord>  ids;

public:
    WordList( Dictionary   & _dict ) : dict( _dict )
    {
        for  ( unsigned  i = 0; i < dict.size(); i++ )
            ids.push_back( WLWord(i ) );
    }
    
    void  del_words_with_repaated_letters();
    void  sort_by_frequence_score();
    void  output_top( int  top );
    string  get_top_word();
    string  get_ith_word( int  i );
    string  get_word( int  i ) const ;
    void  del_words_not_matching_pattern( const string  & pat );
    int  size() const { return  ids.size(); }; 
    int  count_words_matching_pattern( const string  & pat );
    int  count_del_words_matching_pattern( const string  & pat );
    int  guess_score( const string  & guess );
    string  get_best_guess( int  round );
};
    
void   WordList::del_words_with_repaated_letters()
{
    vector<WLWord>  old_ids;

    old_ids = ids;
    ids.resize( 0 );
    for  ( unsigned  i = 0; i < old_ids.size(); i++ ) {
        WLWord  & word = old_ids[ i ];
        int  id = word.get_id();
        string str = dict.word( id );
        if  ( is_no_repeated_letter( str ) )
            ids.push_back( word );        
    }    
}

void  WordList::sort_by_frequence_score()
{
    FrquencyTable  ft;

    for  ( unsigned  i = 0; i < ids.size(); i++ ) {
        WLWord  & word = ids[ i ];
        ft.count( dict.word( word.get_id() ) );
    }
    for  ( unsigned  i = 0; i < ids.size(); i++ ) {
        WLWord  & word = ids[ i ];
        word.set_score( ft.get_score( dict.word( word.get_id() ) ) );
    }
    std::sort(ids.begin(), ids.end(), WLWord_decreasing() );
}

string  WordList::get_word( int  i ) const
{
    assert( ( (int)ids.size() > 0 )  &&  ( 0 <= i ) &&
            ( i < (int)ids.size() ) );
    return   dict.word( ids[ i ].get_id() );
    
}

string  WordList::get_top_word()
{
    assert( (int)ids.size() > 0 );
    return   dict.word( ids[ 0 ].get_id() );
}

string  WordList::get_ith_word( int  i )
{
    assert( i >= 0 );
    assert( ( (int)ids.size() > 0 )  &&  ( i < (int)ids.size() ) );
    
    return   dict.word( ids[ i ].get_id() );
}

void  WordList::output_top( int  top )
{
    if  ( (int)ids.size() < top )
        top  = ids.size();
    for  ( int  ind = 0; ind < top; ind++ ) {
        string  str = dict.word( ids[ ind ].get_id() );
        printf( "%02d: %s     score: %d\n",
                ind + 1, str.c_str(), ids[ ind ].get_score() );
    }        
}


int  WordList::count_words_matching_pattern( const string  & pat )
{
    int  count = 0;
    for  ( unsigned  i = 0; i < ids.size(); i++ ) {
        if  ( is_pattern_match( pat, get_word( i ) ) )
            count++;
    }    
    return  count;
}

int  WordList::count_del_words_matching_pattern( const string  & pat )
{
    int  count = 0;
    for  ( int  i = ids.size()-1; i >= 0;  i-- ) {
        if  ( is_pattern_match( pat, get_word( i ) ) ) {            
            count++;
            ids[ i ] = ids[ ids.size() - 1 ];
            ids.pop_back();                           
        }
    }
    //cout << "ids.size:::: " << ids.size() << "\n";
    return  count;
}


void  WordList::del_words_not_matching_pattern( const string  & pat )
{
    vector<WLWord>  old_ids;

    old_ids = ids;
    ids.resize( 0 );
    for  ( unsigned  i = 0; i < old_ids.size(); i++ ) {
        WLWord  & word = old_ids[ i ];
        int  id = word.get_id();
        string w = dict.word( id );
        if  ( is_pattern_match( pat, w ) )
            ids.push_back( word );        
    }    
}

// Return how many words would survive this guess, in the worst case.
int  WordList::guess_score( const string  & guess )
{
    WordList   twl = *this;

    //cout << "TWL " << twl.size() << "\n";
    
    int  mx = -1;
    while  ( twl.ids.size() > 0 ) {
        //cout << "TWL " << twl.size() << "\n";
        string  pattern = get_pattern( twl.get_word( 0 ), guess );

        int  count = twl.count_del_words_matching_pattern( pattern );
        if  ( count > mx )
            mx = count;
    }
    return  mx;
}


string  WordList::get_best_guess( int  round )
{
    string  guess;

    if  ( round == 1 )
        return  "RAISE";

    //cout << "get best guess\n";
    //cout.flush();
    int  mn = (int)ids.size() + 1000;
    for  ( unsigned  i = 0; i < ids.size(); i++ ) {
        int  score = guess_score( get_word( i ) );
        if  ( score < mn ) {
            mn = score;
            guess = get_word( i );
            //cout << "score : "  << score << " word: " << get_word(i ) << "\n";
            //cout.flush();
        }
        //cout << "      " << i << "     \r";
        //cout.flush();
    }
    //cout << "BEST WORD: " << guess << "\n";
    //cout.flush();
                                               
    return  guess;
}



int   play( const char  * _word, Dictionary & dict, bool f_verbose, string  first_word = ""  )
{
    string  s;

    toUpperCase( _word, s );
    if  ( s.length() != 5 ) {
        fprintf( stderr,
                 "Error: String [%s] has wrong length (should be 5)!\n",
                 _word );
        exit( -1 );
    }

    int  rounds = 0;
    WordList wl( dict );
    do {
        rounds++;
        wl.sort_by_frequence_score();
        if   ( wl.size() == 0 ) {
            fprintf( stderr, "Not in dictionary!\n" );
            exit( -1 );
        }

        //string guess = wl.get_best_guess( rounds );
        string guess = wl.get_top_word();
        if  ( ( rounds == 1 )  &&  ( first_word.length() > 0 ) ) {
            guess = first_word;
        }
        //    guess = "RAISE";
            //guess = "ARIEL";
        
        if ( f_verbose )  { 
            cout << "Best guess: " << guess 
                 << " out of " << wl.size() << " words"
                 << "\n";
            wl.output_top( 25 );
        }
 
        //printf( "Round %d:   Guess: [%s]\n", rounds, guess.c_str() );
        if  ( s.compare( guess ) == 0 )
            break;
        string  pattern = get_pattern( s, guess );
        wl.del_words_not_matching_pattern( pattern );        
    } while  ( true );

    return  rounds;
}


int  play_all( Dictionary & dict )
{
    int  mx;

    int  top = 200;

    WordList wl( dict );
    wl.sort_by_frequence_score();

    mx = -1;
    WordList wall( dict );
    for  ( int  j = 0; j < top; j++ ) {
        string  first_word =  wl.get_ith_word( j );
        int  total = 0;
        for  ( int  i = 0; i < wall.size(); i++ ) {
            string  word = wall.get_word( i );
            int rounds = play( word.c_str(), dict, false, first_word );
            total += rounds;
            if  ( rounds > mx ) {
                mx = rounds;
                cout << word << "   rounds: " << rounds << "\n";
                fflush( stdout );
            }
        }
        printf( "First word: %s  Avg # rounds: %g\n", first_word.c_str(),
                (double)total / (double)wall.size() );
        fflush( stdout );
    }
    return  mx;
}



/////////////////////////////////////////////////////////////////////////

int  main( int  argc, char  ** argv )
{
    Dictionary  dict;

    
    dict.read( "/home/sariel/info/words_5.txt" );

    //wl.del_words_with_repaated_letters();

    if  ( argc == 1 ) {
        printf( "wordle_advisor %s. Use -h for help.\n\n", VERSION );
    }
    if  ( argc == 3 ) {
        if  ( strcasecmp( argv[ 1 ], "-p" ) == 0 ) {
            int  rounds = play( strdupup( argv[ 2 ] ), dict, true );
            cout << argv[ 2 ] << " took " << rounds << " rounds\n";
            return 0;
        }
    }
    if  ( argc == 2 ) {
        if  ( strcasecmp( argv[ 1 ], "-pa" ) == 0 ) {
            play_all( dict );
            return 0;
        }
    }
    
    for  ( int  i = 1; i < argc; i++ ) 
        if  ( ( strcasecmp( argv[ i ], "-h" ) == 0 )
              || ( strcasecmp( argv[ i ], "/h" ) == 0 ) )
            usage();

    WordList wl( dict );
    for  ( int  i = 1; i < argc; i++ ) {
        string  pat( strdupup( argv[ i ] ) );
        pattern_check( pat );
        cout << "pattern : " << pat << "\n";
        wl.del_words_not_matching_pattern( pat );
    }
    wl.sort_by_frequence_score();
    wl.output_top( 15 );
    
    return  0;
}

/* wordle.C - End of File ------------------------------------------*/
