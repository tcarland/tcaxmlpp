/**
  * @file XmlDocument.cpp
  *
  * Copyright(c) 2008-2026 Timothy Charlton Arland <tcarland@gmail.com>
  *
  * @section LICENSE
  *
  * This file is part of tcaxmlpp.
  *
  * tcaxmlpp is free software: you can redistribute it and/or modify
  * it under the terms of the GNU Lesser General Public License as
  * published by the Free Software Foundation, either version 3 of
  * the License, or (at your option) any later version.
  *
  * tcaxmlpp is distributed in the hope that it will be useful,
  * but WITHOUT ANY WARRANTY; without even the implied warranty of
  * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  * GNU Lesser General Public License for more details.
  *
  * You should have received a copy of the GNU Lesser General Public
  * License along with tcaxmlpp.
  * If not, see <http://www.gnu.org/licenses/>.
 **/
#define _TCAXMLPP_XMLDOCUMENT_CPP_

#include <fstream>
#include <climits>

#include "XmlDocument.h"
#include "XmlNode.h"
#include "XmlAttribute.h"

#include <libxml/parser.h>


namespace tcaxmlpp {


bool
XmlDocument::_Libinit = false;

const char*
XmlDocument::_Version = "1.5.0";


//-------------------------------------------------------------//

XmlNode*
XmlDocument::DefaultNodeFactory::operator() ( XmlNode   * parent,
                                              xmlNodePtr  node,
                                              bool        recursive_walk )
{
     return ( new XmlNode(parent, node, recursive_walk) );
}

//-------------------------------------------------------------//

XmlDocument::XmlDocument()
    : _roottag(DEFAULT_ROOT_TAGNAME),
      _doc(nullptr),
      _root(nullptr),
      _nodeFactory(new DefaultNodeFactory()),
      _debug(false),
      _keepBlanks(true)
{
    if ( ! XmlDocument::_Libinit )
        XmlDocument::LibInit();
}


XmlDocument::XmlDocument ( const char * xmlfrag, size_t len )
    : _roottag(DEFAULT_ROOT_TAGNAME),
      _doc(nullptr),
      _root(nullptr),
      _nodeFactory(new DefaultNodeFactory()),
      _debug(false),
      _keepBlanks(true)
{
    if ( ! XmlDocument::_Libinit )
        XmlDocument::LibInit();

    this->readMemory(xmlfrag, len);
}


XmlDocument::XmlDocument ( const std::string & filename, bool create )
    : _roottag(DEFAULT_ROOT_TAGNAME),
      _doc(nullptr),
      _root(nullptr),
      _nodeFactory(new DefaultNodeFactory()),
      _debug(false),
      _keepBlanks(true)
{
    if ( ! XmlDocument::_Libinit )
        XmlDocument::LibInit();

    this->initDocument(filename, create);
}


XmlDocument::~XmlDocument()
{
    this->clearDocument();
    if ( _nodeFactory )
        delete _nodeFactory;
}

//-------------------------------------------------------------//

/** Initializes this XmlDocument object with the provided XML file.
  * The existing doc structure is cleared if any exists.
 **/
bool
XmlDocument::initDocument ( const std::string & filename, bool create )
{
    xmlNodePtr  node;
    bool        result = false;

    if ( XmlDocument::IsReadable(filename) )
    {
        if ( create ) {
            _errStr = "XmlDocument Error, File already exists.";
            result  = false;
        } else {
            result = this->readFile(filename);
        }
    }
    else if ( create )
    {
        _xmlfile = filename;

        if ( _root || _doc )
            this->clearDocument();

        _doc = ::xmlNewDoc((const xmlChar*) "1.0");
        node = ::xmlNewNode(NULL, (const xmlChar*) _roottag.c_str());
        ::xmlDocSetRootElement(_doc, node);

        _root = (*this->_nodeFactory)(nullptr, node);
        _root->setDebug(this->_debug);
        _root->setAttr("Version", std::string(DEFAULT_ROOT_VERSION));
        result = true;
    } else {
        _errStr = "XmlDocument Error, File not found.";
        result  = false;
    }

    return result;
}

//-------------------------------------------------------------//

/**  Returns a boolean indicating the current state of the
  *  underlying xml parser. If the document initialization has
  *  failed or has not yet occured, this returns false
 **/
bool
XmlDocument::documentIsValid() const
{
    if ( nullptr == _doc )
        return false;
    return true;
}

//-------------------------------------------------------------//

/**  Parses the provided string representing a well-formed xml
  *  document or document fragment.
 **/
bool
XmlDocument::readMemory ( const char * xmlblob, size_t len )
{
    bool  result = false;

    if ( _root || _doc )
        this->clearDocument();

    result = this->initParser(xmlblob, len);

    if ( result && _doc ) {
        _root = (*this->_nodeFactory)(nullptr, xmlDocGetRootElement(_doc));
        _root->setDebug(this->_debug);
    } else {
        this->clearDocument();
    }

    return result;
}


/**  Initializes the internal document structure and
  *  parses the provided filename using the
  *  libxml2 Parser
 **/
bool
XmlDocument::readFile ( const std::string & filename )
{
    bool result = false;

    if ( _root || _doc )
        this->clearDocument();

    if ( XmlDocument::IsReadable(filename) ) {
        _xmlfile = filename;
        result = this->initParser(filename);
    } else {
        _errStr = "XmlDocument Error, File not found or not readable: ";
        _errStr.append(filename);
    }

    if ( result && _doc ) {
        _root = (*this->_nodeFactory)(nullptr, xmlDocGetRootElement(_doc));
        _root->setDebug(this->_debug);
    } else {
        this->clearDocument();
    }

    return result;
}

//-------------------------------------------------------------//

/**  Writes out the xml document to the provided filename */
bool
XmlDocument::writeFile ( const std::string & filename )
{
    int r = -1;

    if ( _doc == nullptr ) {
        _errStr = "XmlDocument Error: no document to write";
        return false;
    }

    if ( _encoding.length() == 0 ) {
        r = ::xmlSaveFormatFile(filename.c_str(), _doc, 1);
    } else {
        r = ::xmlSaveFormatFileEnc(filename.c_str(), _doc, _encoding.c_str(), 1);
    }

    if ( r < 0 )
        return false;

    return true;
}

//-------------------------------------------------------------//

/**  Sets a DTD file to be used for validation.
  *  Currently supported in conjunction with the
  *  Parser API, this must be set prior to calling
  *  readFile().
 **/
void
XmlDocument::setDTDFile ( const std::string & filename )
{
    _dtdfile = filename;
}

//-------------------------------------------------------------//

/**  Saves the internal xml document back to the original file.
  *  This will return false if the document was initialized by
  *  memory instead of by a file.
 **/
bool
XmlDocument::saveDocument()
{
    if ( _xmlfile.length() == 0 )
        return false;
    return this->writeFile(_xmlfile);
}


/**  Clears the document object of all data structures, essentially
  *  resetting the object to nil. Note this no longer calls the global
  *  xmlCleanupParser(); see XmlDocument::LibCleanup().
 **/
void
XmlDocument::clearDocument()
{
    if ( _root ) {
        delete _root;
        _root = nullptr;
    }
    if ( _doc ) {
        xmlFreeDoc(_doc);
        _doc = nullptr;
    }
}

//-------------------------------------------------------------//

/**  Sets a new XmlNodeFactory handler, overriding and releasing any
  *  existing or default handler.
 **/
void
XmlDocument::setNodeFactory ( XmlNodeFactory * nodeFactory )
{
    if ( this->_nodeFactory )
        delete _nodeFactory;
    _nodeFactory = nodeFactory;
    return;
}

//-------------------------------------------------------------//

/**  Returns a pointer to the document's root XmlNode
  *  object or nullptr if none exists.
 **/
XmlNode*
XmlDocument::getRootNode()
{
    return _root;
}


/**  Sets a new document root node and returns the old detached
  *  root node or nullptr if none exists.  The erase boolean allows
  *  the setting of a new root node and forcing the immediate
  *  delete of the old root node also returning nullptr.
  *  This is the default behavior unless erase is false, in
  *  which case the detached node is returned, and it is the
  *  callers responsibility to free the object.
  *  If no underlying document exists yet (eg. default constructed),
  *  a new empty document is created to hold the root node.
 **/
XmlNode*
XmlDocument::setRootNode ( XmlNode * node, bool erase )
{
    XmlNode*    tmp = nullptr;
    xmlNodePtr  n;

    if ( node == nullptr || node->getNode() == nullptr )
        return nullptr;

    if ( _doc == nullptr )
    {
        if ( (_doc = ::xmlNewDoc((const xmlChar*) "1.0")) == nullptr ) {
            _errStr = "XmlDocument Error: unable to allocate document";
            return nullptr;
        }
    }

    if ( _root )
    {
        n = _root->getNode();
        if ( n->parent )
            ::xmlUnlinkNode(n);
        tmp = _root;
    }

    n = node->getNode();

    if ( node->getParent() )
    {
        node->getParent()->removeNode(node);
        node->setParent(nullptr);

        if ( n->parent )
            ::xmlUnlinkNode(n);
    }

    ::xmlDocSetRootElement(_doc, n);
    ::xmlSetTreeDoc(n, _doc);
    _root = node;

    if ( erase && tmp != nullptr ) {
        delete tmp;
        tmp = nullptr;
    }

    return tmp;
}

//-------------------------------------------------------------//

/**  Renames the root element */
void
XmlDocument::setRootTagName ( const std::string & tagname )
{
    xmlNodePtr  n;

    _roottag = tagname;

    if ( _root == nullptr )
        return;

    n = _root->getNode();
    ::xmlNodeSetName(n, (const xmlChar*) _roottag.c_str());

    return;
}

//-------------------------------------------------------------//

/**  Internal function utilizing libxml2 Parser API.
  *  The parser uses the DOM model keeping all document
  *  and tree elements in memory. The XmlNode objects
  *  will keep a reference to their respective node
  *  pointers to provide a 'live' interface to xml tree
  *  elements.
 **/
bool
XmlDocument::initParser ( const std::string & filename )
{
    if ( filename.length() > 0 )
        _doc = ::xmlReadFile(filename.c_str(), nullptr, this->parserOptions());

    if ( _doc == nullptr ) {
        _errStr = "XmlDocument Error: parse error in XML document: ";
        _errStr.append(filename);
        return false;
    }

    if ( ! this->validate() )
        return false;

    if ( _doc->encoding )
        _encoding = (const char*) _doc->encoding;

    return true;
}


/**  Initializes the internal xml doc document by parsing the
  *  provided xml string
 **/
bool
XmlDocument::initParser ( const char * xmlblob, size_t len )
{
    if ( xmlblob == nullptr || len > INT_MAX ) {
        _errStr = "XmlDocument Error: invalid xml buffer";
        return false;
    }

    _doc = ::xmlReadMemory(xmlblob, (int) len, nullptr, nullptr, this->parserOptions());

    if ( _doc == nullptr ) {
        _errStr = "XmlDocument Error in parse: xml malformed";
        return false;
    }

    if ( ! this->validate() )
        return false;

    if ( _doc->encoding )
        _encoding = (const char*) _doc->encoding;

    return true;
}

//-------------------------------------------------------------//

/**  Validates the internal document using the defined DTD. If no dtd
  *  has been defined, the validation is not attempted and this simply
  *  returns true. On failure, the error string is set accordingly.
 **/
bool
XmlDocument::validate()
{
    xmlDtdPtr        dtd;
    xmlValidCtxtPtr  ctxt;
    int              valid;

    if ( _doc == nullptr )
        return false;

    if ( _dtdfile.empty() )
        return true;

    dtd = ::xmlParseDTD(nullptr, (const xmlChar*) _dtdfile.c_str());

    if ( dtd == nullptr ) {
        _errStr = "XmlDocument Error: unable to parse DTD file: ";
        _errStr.append(_dtdfile);
        return false;
    }

    if ( (ctxt = ::xmlNewValidCtxt()) == nullptr ) {
        _errStr = "XmlDocument Error: unable to allocate validation context";
        ::xmlFreeDtd(dtd);
        return false;
    }

    valid = ::xmlValidateDtd(ctxt, _doc, dtd);

    ::xmlFreeValidCtxt(ctxt);
    ::xmlFreeDtd(dtd);

    if ( ! valid ) {
        _errStr = "XmlDocument Error: XML failed DTD validation";
        return false;
    }

    return true;
}

//-------------------------------------------------------------//

/**  attachNode - Adds the provided node to the provided parent
  *  ensuring that the undlerlying document pointers are properly
  *  relinked.
 **/
bool
XmlDocument::attachNode ( XmlNode * parent, XmlNode * node )
{
    xmlNodePtr  p, n;

    if ( parent == nullptr || node == nullptr )
        return false;

    p = parent->getNode();
    n = node->getNode();

    if ( p == nullptr || n == nullptr )
        return false;

    ::xmlUnlinkNode(n);
    ::xmlAddChild(p, n);
    ::xmlSetTreeDoc(n, _doc);

    node->setParent(parent);
    parent->addNode(node);

    return true;
}

//-------------------------------------------------------------//

/**  Returns the libxml2 parser options (xmlParserOption flags)
  *  used when reading a document.
 **/
int
XmlDocument::parserOptions() const
{
    int opts = 0;

    if ( ! _keepBlanks )
        opts |= XML_PARSE_NOBLANKS;

    return opts;
}

//-------------------------------------------------------------//

/**  Sets whether ignorable whitespace (blank text nodes between
  *  elements) is kept when parsing. The default is true, which
  *  results in whitespace-only 'text' child nodes. This must be
  *  set prior to readFile(), readMemory() or initDocument().
 **/
void
XmlDocument::setKeepBlanks ( bool keep )
{
    this->_keepBlanks = keep;
}

bool
XmlDocument::getKeepBlanks() const
{
    return this->_keepBlanks;
}

//-------------------------------------------------------------//

/**  Sets the debug flag, which is also applied to the root node
  *  and all of its children if a document exists.
 **/
void
XmlDocument::setDebug ( bool d )
{
    this->_debug = d;

    if ( _root )
        _root->setDebug(d);
}


const std::string &
XmlDocument::getErrorStr() const
{
    return _errStr;
}

//-------------------------------------------------------------//

/**  Determines whether the file exists and is readable. */
bool
XmlDocument::IsReadable ( const std::string & filename )
{
    std::ifstream ifn(filename.c_str());

    if ( !ifn )
        return false;

    ifn.close();
    return true;
}

//-------------------------------------------------------------//

void
XmlDocument::LibInit()
{
    LIBXML_TEST_VERSION;
    _Libinit = true;
}

//-------------------------------------------------------------//

const char*
XmlDocument::Version()
{
    return _Version;
}

//-------------------------------------------------------------//

/**  Releases libxml2's global parser state via xmlCleanupParser().
  *  This should be called at most once, at application exit, after
  *  all XmlDocument objects have been destroyed and when no other
  *  code in the process is using libxml2.
 **/
void
XmlDocument::LibCleanup()
{
    ::xmlCleanupParser();
    _Libinit = false;
}

//-------------------------------------------------------------//

std::string
XmlDocument::NodeToString ( XmlNode * node )
{
    xmlBufferPtr  xmlbuf;
    std::string   nodestr = "";

    if ( node == nullptr )
        return nodestr;

    if ( (xmlbuf = ::xmlBufferCreate()) == nullptr )
        return nodestr;


    ::xmlNodeDump(xmlbuf, _doc, node->getNode(), 0, 0);
    nodestr.assign( (const char*) ::xmlBufferContent(xmlbuf) );
    ::xmlBufferFree(xmlbuf);

    return nodestr;
}

//-------------------------------------------------------------//

}  // namespace

/*  _TCAXMLPP_XMLDOCUMENT_CPP_  */
