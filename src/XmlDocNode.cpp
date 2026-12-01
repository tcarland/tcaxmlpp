/**
  * @file XmlDockNode.cpp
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
#define _TCAXMLPP_XMLDOCNODE_CPP_

#include "XmlDocNode.h"


namespace tcaxmlpp {


XmlNode*
XmlDocNodeFactory::operator() ( XmlNode * parent, xmlNodePtr node, bool r )
{
    return( (XmlNode*) new XmlDocNode(_doc, parent, node, r) );
}


/** 
 *  The XmlDocNode class provides a convenient XmlNode heirarchy
 *  that keeps a pointer to the parent XmlDocument container object
 *  for a given node. This also serves as a simple example of using
 *  the XmlNodeFactory class for creating specialized XmlNode objects.
 *
 *  Note that XmlNodeFactory is only invoked for the root level node.
 *  Child node types are determined by overriding XmlNode::recursiveWalk().
 *  Since virtual calls made from the XmlNode base constructor do not
 *  reach the derived class, a derived node must pass 'false' for the
 *  base class recursive_walk and perform the walk itself, as done here.
 */
XmlDocNode::XmlDocNode ( XmlDocument * doc,
                         XmlNode     * parent,
                         xmlNodePtr    node,
                         bool          recurse )
    : XmlNode(parent, node, false),
      _doc(doc)
{
    if ( _node && recurse ) {
        this->recursiveWalk();
        this->readNodeAttributes();
    }
}


/**  Creates XmlDocNode children holding the same document reference. */
void
XmlDocNode::recursiveWalk()
{
    xmlNodePtr  chld;

    for ( chld = _node->children; chld; chld = chld->next )
        this->addNode(new XmlDocNode(_doc, this, chld, true));
}


/**  Alias for getDocument() */
XmlDocument*
XmlDocNode::getXmlDocument()
{
    return this->getDocument();
}


XmlDocument*
XmlDocNode::getDocument()
{
    return this->_doc;
}

}  // namespace

//  _TCAXMLPP_XMLDOCNODE_CPP_
