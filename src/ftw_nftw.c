/*
 * $Id: ftw_nftw.c,v 1.5 2006-01-08 12:04:22 obarthel Exp $
 *
 * :ts=4
 *
 * Portable ISO 'C' (1994) runtime library for the Amiga computer
 * Copyright (c) 2002-2015 by Olaf Barthel <obarthel (at) gmx.net>
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 *   - Redistributions of source code must retain the above copyright
 *     notice, this list of conditions and the following disclaimer.
 *
 *   - Neither the name of Olaf Barthel nor the names of contributors
 *     may be used to endorse or promote products derived from this
 *     software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
 * IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE
 * ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR CONTRIBUTORS BE
 * LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR
 * CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF
 * SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS; OR BUSINESS
 * INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY, WHETHER IN
 * CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
 * ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 */

/****************************************************************************/

/* The following is not part of the ISO 'C' (1994) standard. */

/****************************************************************************/

/*
 * This nftw() implementation builds heavily on existing functionality and could certainly
 * be made more efficient.
 */

/****************************************************************************/

#ifndef	_FTW_HEADERS_H
#include "ftw_headers.h"
#endif /* _FTW_HEADERS_H */

/****************************************************************************/

struct walk_name
{
	struct walk_name *next;
	char name[1];
};

struct walk_directory
{
	const struct walk_directory *parent;
	dev_t device;
	ino_t inode;
};

struct walk_context
{
	ftw_callback simple;
	nftw_callback extended;
	int flags;
	dev_t root_device;
};

/****************************************************************************/

/* Retain directory names before descending. This holds at most one DIR
   open regardless of the path depth or the caller's descriptor limit. */
static int
read_names(DIR *directory,struct walk_name **names)
{
	struct walk_name **tail = names;
	struct dirent *entry;

	for(;;)
	{
		size_t length;
		struct walk_name *name;

		__set_errno(0);
		entry = readdir(directory);
		if(entry == NULL)
			return(__get_errno() == 0 ? OK : ERROR);

		if(strcmp(entry->d_name,".") == 0 || strcmp(entry->d_name,"..") == 0)
			continue;

		length = strlen(entry->d_name);
		name = malloc(sizeof(*name) + length);
		if(name == NULL)
			return(ERROR);

		name->next = NULL;
		memcpy(name->name,entry->d_name,length + 1);
		*tail = name;
		tail = &name->next;
	}
}

/****************************************************************************/

static int
visit(const struct walk_context *context,const char *path,const struct stat *info,
	int type,struct FTW *where)
{
	if(context->extended != NULL)
		return(context->extended(path,info,type,where));

	return(context->simple(path,info,type));
}

/****************************************************************************/

static int
walk(struct walk_context *context,const char *path,int base,int level,
	const struct walk_directory *parent,int *prune)
{
	const char *lookup = path;
	struct walk_directory current;
	struct walk_name *names = NULL;
	DIR *directory = NULL;
	struct stat info;
	struct FTW where;
	char *old_cwd = NULL;
	char *child_path = NULL;
	int changed_directory = FALSE;
	int status,type;
	int result = ERROR;
	int error;

	if(__check_abort_enabled)
		__check_abort();

	if(level > 0 && FLAG_IS_SET(context->flags,FTW_CHDIR))
		lookup = path + base;

	memset(&info,0,sizeof(info));
	if(FLAG_IS_SET(context->flags,FTW_PHYS))
		status = lstat(lookup,&info);
	else
		status = stat(lookup,&info);

	if(status != OK)
	{
		error = __get_errno();
		if(error != ENOENT && error != EACCES && error != ELOOP)
			return(ERROR);

		if(context->extended != NULL && error == ENOENT &&
		   FLAG_IS_CLEAR(context->flags,FTW_PHYS) &&
		   lstat(lookup,&info) == OK && S_ISLNK(info.st_mode))
			type = FTW_SLN;
		else
			type = FTW_NS;
	}
	else if(context->extended != NULL && S_ISLNK(info.st_mode))
		type = FTW_SL;
	else
		type = S_ISDIR(info.st_mode) ? FTW_D : FTW_F;

	if(status == OK)
	{
		if(level == 0)
			context->root_device = info.st_dev;
		else if(FLAG_IS_SET(context->flags,FTW_MOUNT) && info.st_dev != context->root_device)
			return(OK);
	}

	where.base = base;
	where.level = level;
	where.quit = 0;

	if(type != FTW_D)
	{
		result = visit(context,path,&info,type,&where);
		goto out;
	}

	current.parent = parent;
	current.device = info.st_dev;
	current.inode = info.st_ino;

	/* stat() follows directory links. Do not descend into an ancestor. */
	if(current.inode != 0 || current.device != 0)
	{
		for(; parent != NULL; parent = parent->parent)
			if(parent->device == current.device && parent->inode == current.inode)
				return(OK);
	}

	directory = opendir(lookup);
	if(directory == NULL)
	{
		if(__get_errno() == EACCES)
			result = visit(context,path,&info,FTW_DNR,&where);
		goto out;
	}

	if(FLAG_IS_CLEAR(context->flags,FTW_DEPTH))
	{
		result = visit(context,path,&info,FTW_D,&where);
		if(result != OK || where.quit != 0)
			goto out;
	}
	result = ERROR;

	if(FLAG_IS_SET(context->flags,FTW_CHDIR))
	{
		old_cwd = malloc(PATH_MAX + 1);
		if(old_cwd == NULL || getcwd(old_cwd,PATH_MAX + 1) == NULL || chdir(lookup) != OK)
			goto out;

		changed_directory = TRUE;
	}

	result = read_names(directory,&names);
	error = __get_errno();
	if(closedir(directory) != OK && result == OK)
	{
		result = ERROR;
		error = __get_errno();
	}
	directory = NULL;
	__set_errno(error);

	if(result == OK && names != NULL)
	{
		size_t length = strlen(path);

		child_path = malloc(length + NAME_MAX + 2);
		if(child_path == NULL)
		{
			result = ERROR;
			goto out;
		}

		memcpy(child_path,path,length);
		if(length != 0 && path[length - 1] != ':' && path[length - 1] != '/')
			child_path[length++] = '/';

		while(names != NULL)
		{
			struct walk_name *name = names;
			int child_prune = 0;

			names = name->next;
			strcpy(child_path + length,name->name);
			free(name);

			result = walk(context,child_path,(int)length,level + 1,&current,&child_prune);
			if(result != OK || child_prune)
				break;
		}
	}

 out:

	error = __get_errno();

	if(directory != NULL)
		closedir(directory);

	if(changed_directory && chdir(old_cwd) != OK && result == OK)
	{
		result = ERROR;
		error = __get_errno();
	}

	while(names != NULL)
	{
		struct walk_name *name = names;
		names = name->next;
		free(name);
	}
	free(old_cwd);
	free(child_path);
	__set_errno(error);

	if(result == OK && type == FTW_D && FLAG_IS_SET(context->flags,FTW_DEPTH))
		result = visit(context,path,&info,FTW_DP,&where);

	if(FLAG_IS_SET(where.quit,FTW_PRUNE))
		*prune = 1;

	return(result);
}

/****************************************************************************/

int
__ftw_walk(const char *path,ftw_callback simple,nftw_callback extended,int fd_limit,int flags)
{
	struct walk_context context;
	char *trimmed = NULL;
	size_t length,base;
	int prune = 0;
	int result,error;

	if(path == NULL || (simple == NULL && extended == NULL))
	{
		__set_errno(EFAULT);
		return(ERROR);
	}

	if(fd_limit <= 0 || (flags & ~FTW_ALL_FLAGS) != 0)
	{
		__set_errno(EINVAL);
		return(ERROR);
	}

	length = strlen(path);
	if(length > 1 && path[length - 1] == '/' && path[length - 2] != '/')
	{
		trimmed = strdup(path);
		if(trimmed == NULL)
			return(ERROR);

		trimmed[--length] = '\0';
		path = trimmed;
	}

	base = length;
	while(base > 0 && path[base - 1] != '/' && path[base - 1] != ':')
		base--;
	if(base == length && base > 0)
		base--;

	context.simple = simple;
	context.extended = extended;
	context.flags = flags;
	context.root_device = 0;
	result = walk(&context,path,(int)base,0,NULL,&prune);
	error = __get_errno();
	free(trimmed);
	__set_errno(error);
	return(result);
}

/****************************************************************************/

int
nftw(const char *path,int (*func)(const char *,const struct stat *,int,struct FTW *),int fd_limit,int flags)
{
	return(__ftw_walk(path,NULL,func,fd_limit,flags));
}
