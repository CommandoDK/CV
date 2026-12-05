/*
Knifes and gore should be removed from the player model when the player is healed.
 100 health -> no knives and no gore
  trap_G2API_ClearSkinGore ( cent->ghoul2 );
  CG_ClearStickies( cent->currentState.clientNum )

Knifes can be taken out at the cost of further damage?

Knifes should be copied to the corpse when a player dies
 make body_touch function on server to pickup knifes from corpses
  how to update this on the client without a new event# ?
   parameter to pickup event
*/
#include "cg_local.h"

const char*	hitLocationToBone[] =
{
//	"",				// HL_NONE				0x00000000
															// Commando.DK, 2013-08-07 09:02
	"rtarsal",		// HL_FOOT_RT			0x00000001		// foot_r
	"ltarsal",		// HL_FOOT_LT			0x00000002		// foot_l
	"*thigh_r",		// HL_LEG_UPPER_RT		0x00000004
	"*thigh_l",		// HL_LEG_UPPER_LT		0x00000008
	"*calf_r",		// HL_LEG_LOWER_RT		0x00000010

	"*calf_l",		// HL_LEG_LOWER_LT		0x00000020
	"*hand_r",		// HL_HAND_RT			0x00000040
	"*hand_l",		// HL_HAND_LT			0x00000080
	"rradius",		// HL_ARM_RT			0x00000100
	"lradius",		// HL_ARM_LT			0x00000200

	"*head_t",		// HL_HEAD				0x00000400
	"*hip_fr",		// HL_WAIST				0x00000800

	"model_root",	// HL_UNDEFINED			0x00001000
	"*back",		// HL_HEART				0x00002000		// *uchest_l
	"pelvis",		// HL_BACK				0x00004000		// *hip_fr

	"*shldr_r",		// HL_CHEST_RT			0x00008000
	"*shldr_l",		// HL_CHEST_LT			0x00010000
	"*back",		// HL_CHEST				0x00020000		// *uchest_l
	"*neckg",		// HL_NECK				0x00040000		// cervical
	"pelvis",		// HL_GROIN				0x00080000		// *hip_fr
// Use head for these
/*
	"",
	"",
	"",				// HL_BRAIN				0x00400000		// Brain + ears and eyes because dismemberments of them will look like the brain was hit too
	"",				// HL_FACE				0x00800000		// head_front_mid and head_front_lower
*/
};

#define STICKIES_MAX	96

typedef struct
{
//	unsigned int	acn;		// Ancienity
//	unsigned char	type;		// Weapon model to show
	unsigned char	owner;		// Player or corpse
	int				boltIndex;
	vec3_t			offset;
	vec3_t			axis[3];
} Sticky_t;

Sticky_t Stickies[STICKIES_MAX];
unsigned char	StickiesIndex;
//unsigned int	StickiesAcn;


#define RemoveSticky( index )	Stickies[index] = Stickies[--StickiesIndex]

// Clear all stickies belonging to a player
void CG_ClearStickies( unsigned char owner )
{
	unsigned char i = 0;

	while ( i < StickiesIndex )
	{
		if ( Stickies[i].owner == owner )
			RemoveSticky( i );
		else
			i++;
	}
}

void CG_TransferStickies( unsigned char old_owner, unsigned char new_owner )
{
	unsigned char i;

	for ( i = 0 ; i < StickiesIndex ; i++ )
		if ( Stickies[i].owner == old_owner )
			Stickies[i].owner = new_owner;
}

// Commando.DK, 2013-06-09 18:44
/*
// Finds the length along the axis where the normal plane of the axis contains the point
// point and axis MUST be unitvectors.
vec_t UnitOffset( vec3_t point, vec3_t axis )
{
	float cat = Distance( point, axis ) / 2;		// cathetus A in a right triangle where cathetus B is the median of axis and point.
	return cos( 2 * asin( cat ) );					// The hypotenuse must be 1, hence cathetus A can be regarded as sine to the angle.
}

void FindMatrixOffset( const mdxaBone_t matrix, const vec3_t point, vec3_t out )
{
	float	factor;
	vec3_t	hyp, tmp;
	tmp[0] = matrix.matrix[0][3];
	tmp[1] = matrix.matrix[1][3];
	tmp[2] = matrix.matrix[2][3];
	VectorSubtract( point, tmp, hyp );
	factor = VectorNormalize( hyp );
	// fwd, right, up and hyp are unit-vectors, so they have the same lenght.
	tmp[0] = matrix.matrix[0][0];
	tmp[1] = matrix.matrix[1][0];
	tmp[2] = matrix.matrix[2][0];
	out[0] = UnitOffset( hyp, tmp );
	tmp[0] = matrix.matrix[0][1];
	tmp[1] = matrix.matrix[1][1];
	tmp[2] = matrix.matrix[2][1];
	out[1] = UnitOffset( hyp, tmp );
	tmp[0] = matrix.matrix[0][2];
	tmp[1] = matrix.matrix[1][2];
	tmp[2] = matrix.matrix[2][2];
	out[2] = UnitOffset( hyp, tmp );
	VectorScale( out, factor, out );
}
*/
/*
void FindMatrixOffset( const mdxaBone_t matrix, const vec3_t point, const vec3_t dir, vec3_t offset, vec3_t relDir )
{
	vec3_t	hyp, axis;

	hyp[0] = matrix.matrix[0][3];
	hyp[1] = matrix.matrix[1][3];
	hyp[2] = matrix.matrix[2][3];
	VectorSubtract( point, hyp, hyp );

	axis[0] = matrix.matrix[0][0];
	axis[1] = matrix.matrix[1][0];
	axis[2] = matrix.matrix[2][0];
	offset[0] = DotProduct( axis, hyp );
	relDir[0] = DotProduct( axis, dir );

	axis[0] = matrix.matrix[0][1];
	axis[1] = matrix.matrix[1][1];
	axis[2] = matrix.matrix[2][1];
	offset[1] = DotProduct( axis, hyp );
	relDir[1] = DotProduct( axis, dir );

	axis[0] = matrix.matrix[0][2];
	axis[1] = matrix.matrix[1][2];
	axis[2] = matrix.matrix[2][2];
	offset[2] = DotProduct( axis, hyp );
	relDir[2] = DotProduct( axis, dir );
}
*/
// Find the offset and axis of an impacted missile in the provided matrix
// fwd MUST be a unitvector
void FindMatrixOffset( const mdxaBone_t matrix, const vec3_t point, vec3_t fwd, vec3_t offset, vec3_t* axis_o )
{
	vec3_t		hyp, axis;
	vec3_t		right, up;

	// Moved to CG_RegisterStickyMissile. - Commando.DK, 2013-09-05 19:45
	//VectorNormalize( fwd );		// fwd was the noraml of the surfece. It is now the velocity of the missile. - Commando.DK, 2013-08-05 19:00
	//VectorInverse( fwd );			// Knife world model points toward -X

	// Make 'up' the perpendicular vector that is highest
	if ( fabs(fwd[2]) < 1 )
	{
		// Commando.DK, 2013-09-07 18:21
		/*
		vectoangles( fwd, hyp );
		VectorScale( fwd, sin( DEG2RAD(hyp[PITCH]) ), up );		// The scale should be negated, but pitch (right axis) is already inversed by default
		up[2] += 1;
		VectorNormalize( up );
		*/
		up[2] = sqrt(fwd[0]*fwd[0]+fwd[1]*fwd[1]);
		up[1] = -fwd[1] * fwd[2] / up[2];
		up[0] = -fwd[0] * fwd[2] / up[2];
	}
	else
	{
		up[0] = 1;
		up[1] = up[2] = 0;
	}
	CrossProduct( fwd, up, right );
/*
if ( cg_gun_x.integer & 1 )
	VectorInverse( right );
if ( cg_gun_y.integer & 1 )
	VectorInverse( fwd );
if ( cg_gun_z.integer & 1 )
	VectorInverse( up );
*/
if ( cg_sticky.integer & 2 )
{
Com_Printf( " fwd  : %0.2f %0.2f %0.2f\n", fwd[0], fwd[1], fwd[2] );
Com_Printf( " right: %0.2f %0.2f %0.2f\n", right[0], right[1], right[2] );
Com_Printf( " up   : %0.2f %0.2f %0.2f\n", up[0], up[1], up[2] );
}

	hyp[0] = matrix.matrix[0][3];
	hyp[1] = matrix.matrix[1][3];
	hyp[2] = matrix.matrix[2][3];
	VectorSubtract( point, hyp, hyp );

	axis[0] = matrix.matrix[0][0];
	axis[1] = matrix.matrix[1][0];
	axis[2] = matrix.matrix[2][0];
	offset[0] = DotProduct( axis, hyp );
	axis_o[0][0] = DotProduct( axis, right );
	axis_o[1][0] = DotProduct( axis, fwd );
	axis_o[2][0] = DotProduct( axis, up );

	axis[0] = matrix.matrix[0][1];
	axis[1] = matrix.matrix[1][1];
	axis[2] = matrix.matrix[2][1];
	offset[1] = DotProduct( axis, hyp );
	axis_o[0][1] = DotProduct( axis, right );
	axis_o[1][1] = DotProduct( axis, fwd );
	axis_o[2][1] = DotProduct( axis, up );

	axis[0] = matrix.matrix[0][2];
	axis[1] = matrix.matrix[1][2];
	axis[2] = matrix.matrix[2][2];
	offset[2] = DotProduct( axis, hyp );
	axis_o[0][2] = DotProduct( axis, right );
	axis_o[1][2] = DotProduct( axis, fwd );
	axis_o[2][2] = DotProduct( axis, up );
}


void CG_RegisterStickyMissile( entityState_t *es, vec3_t endPoint )
{
	unsigned char	i;
	vec3_t			dir;		// Moved from parameters. Now set by call to BG_EvaluateTrajectoryDelta. - Commando.DK, 2013-08-06 20:25
	playerBody_t*	body;
	mdxaBone_t		matrix;
	//vec3_t		dummy;
	int				hitLoc = es->time2;
	centity_t		*cent = CG_GetEntity( es->otherEntityNum );

	i = weaponData[es->weapon].attack[!!(cent->currentState.eFlags & EF_ALT_FIRING)]->ammoIndex;
//if ( cg_sticky.integer & 2 )
//Com_Printf( "CG_RegisterStickyMissile: ammoIndex %i, other: %i\n", i, es->otherEntityNum );
	switch ( i )
	{
		case AMMO_KNIFE:
			break;
		default:
			return;
	}

	// Find where the missile hits the ghoul2 model inside the hitbox.
	//CG_SinglePlayerTrace( &G2Trace, PLAYER, cent->lerpOrigin, extrapolate endPoint )		// Make the server send this

	// Find what boltbone to relate to
	for ( i = 0 ; i < 20 ; i++ )
		if ( hitLoc & 1<<i )
			break;
	if ( i == 20 )
		i = 10;

if ( cg_sticky.integer & 2 )
Com_Printf( "CG_RegisterStickyMissile: hitLoc %i %s, bone %i %s\n", hitLoc, BG_GetHitLocationText( hitLoc, qtrue ), i, hitLocationToBone[i] );
	hitLoc = trap_G2API_AddBolt( cent->ghoul2, 0, hitLocationToBone[i] );
	if ( hitLoc < 0 )
		return;

if ( cg_sticky.integer & 2 )
Com_Printf( " Got Bolt\n" );
	// Get the matrix of the bone
	body = cent->currentState.eType == ET_BODY ? &bg_corpses[cent->miscIndex-1] : &cgs.clientinfo[ cent->currentState.clientNum ].body;										// Commando.DK, 2012-02-19 20:02
	if ( !trap_G2API_GetBoltMatrix( cent->ghoul2, 0, hitLoc, &matrix, body->bones[ModelRoot].angles, cent->lerpOrigin, cg.time, cgs.gameModels, cent->modelScale ) )		// cent->lerpAngles
		return;

if ( cg_sticky.integer & 2 )
Com_Printf( " Got Matrix\n" );
	if ( StickiesIndex == STICKIES_MAX )
	/*
	{
		unsigned char lowest = 0;

		for ( i = 1 ; i < STICKIES_MAX ; i++ )
			if ( Stickies[i].acn < Stickies[lowest].acn )
				lowest = i;

		RemoveSticky( lowest );
	}
	*/
		RemoveSticky( rand() % STICKIES_MAX );

	// Commando.DK, 2013-08-06 21:15
	es->pos.trType = TR_LIGHTGRAVITY;
	BG_EvaluateTrajectoryDelta( &es->pos, cg.snap->serverTime, dir );
	// Moved from FindMatrixOffset. The entity is unlinked after this so there's no need to restore trType. - Commando.DK, 2013-09-05 19:45
	//es->pos.trType = TR_STATIONARY;
	VectorNormalize( dir );
	VectorInverse( dir );		// Weapon models point toward -Y (Modwiev axis)

	// Commando.DK, 2013-06-09 18:04
	//FindMatrixOffset( matrix, endPoint, Stickies[StickiesIndex].offset );
	/*
	FindMatrixOffset( matrix, endPoint, dir, Stickies[StickiesIndex].offset, relDir );		// find the position and direction relative to the axis of the limb
	vectoangles( relDir, relDir );									// Convert the relative direction to a set of angles
	Stickies[StickiesIndex].angles[PITCH] = 0 + cg_gun_x.value;
	Stickies[StickiesIndex].angles[YAW] = relDir[YAW] + 90 + cg_gun_y.value;
	Stickies[StickiesIndex].angles[ROLL] = relDir[PITCH] + cg_gun_z.value;
	*/
	FindMatrixOffset( matrix, endPoint, dir, Stickies[StickiesIndex].offset, Stickies[StickiesIndex].axis );

	// If other weapon models need to be handled, enable this and swap fwd and right parms to DotProduct cals in FindMatrixOffset. - Commando.DK, 2013-09-05 19:54
	/*
	// Knife world model points toward -X (Modwiev axis)
	if ( es->weapon == WP_KNIFE )
	{
		VectorCopy( Stickies[StickiesIndex].axis[1], vel );
		VectorCopy( Stickies[StickiesIndex].axis[0], Stickies[StickiesIndex].axis[1] );
		VectorScale( vel, -1, Stickies[StickiesIndex].axis[0] );
	}
	*/

	Stickies[StickiesIndex].boltIndex = hitLoc;
	Stickies[StickiesIndex].owner = cent->currentState.number;
	//Stickies[StickiesIndex].type = es->weapon;
	//Stickies[StickiesIndex].acn = StickiesAcn++;

/*
if ( cg_sticky.integer & 2 )
{
Com_Printf( "CG_RegisterStickyMissile: index %i, owner: %i, bolt: %i %s %s\n", StickiesIndex, Stickies[StickiesIndex].owner, Stickies[StickiesIndex].boltIndex, hitLocationToBone[i], BG_GetHitLocationText( es->time2, qtrue ) );
Com_Printf( " offset: %0.2f %0.2f %0.2f\n", Stickies[StickiesIndex].offset[0], Stickies[StickiesIndex].offset[1], Stickies[StickiesIndex].offset[2] );
Com_Printf( " lerpOrigin: %0.2f %0.2f %0.2f\n", cent->lerpOrigin[0], cent->lerpOrigin[1], cent->lerpOrigin[2] );
}
*/
	StickiesIndex++;
}

void CG_DrawStickyMissiles( void )
{
	unsigned char	i;
	vec3_t			axis, tmp;
	mdxaBone_t		matrix;
	centity_t*		cent;
	refEntity_t		RefEnt;
	playerBody_t*	body;

	if ( !cg_sticky.integer )
		return;

	memset( &RefEnt, 0, sizeof( RefEnt ) );

	for ( i = 0 ; i < StickiesIndex ; i++ )
	{
		cent = CG_GetEntity ( Stickies[i].owner );

if ( cg_sticky.integer & 4 )
Com_Printf( "CG_DrawStickyMissiles Owner: %i, boltIndex %i\n", Stickies[i].owner, Stickies[i].boltIndex );

		// Get the matrix of the bone
		// Commando.DK, 2012-02-19 20:33
		/*
		if ( !trap_G2API_GetBoltMatrix( cent->ghoul2, 0, Stickies[i].boltIndex, &matrix, cent->lerpAngles, cent->lerpOrigin, cg.time, cgs.gameModels, cent->modelScale )
		  || !cent->currentValid )		// E.g. unlinked BodyQueue entity or a disconnected player
		{
			CG_ClearStickies( Stickies[i].owner );
		*/
		if ( !cent->currentValid )		// E.g. unlinked BodyQueue entity or a disconnected player
			continue;
		body = cent->currentState.eType == ET_BODY ? &bg_corpses[cent->miscIndex-1] : &cgs.clientinfo[ Stickies[i].owner ].body;
		if ( !trap_G2API_GetBoltMatrix( cent->ghoul2, 0, Stickies[i].boltIndex, &matrix, body->bones[ModelRoot].angles, cent->lerpOrigin, cg.time, cgs.gameModels, cent->modelScale ) )
		{
			RemoveSticky( i );

if ( cg_sticky.integer & 2 )
Com_Printf( "CG_DrawStickyMissiles GetBoltMatrix failed\n" );
			i--;
			continue;
		}

		RefEnt.origin[0] = matrix.matrix[0][3];
		RefEnt.origin[1] = matrix.matrix[1][3];
		RefEnt.origin[2] = matrix.matrix[2][3];
		// Commando.DK, 2013-06-10 17:12
		/*
		axis[0] = matrix.matrix[0][0];
		axis[1] = matrix.matrix[1][0];
		axis[2] = matrix.matrix[2][0];
		VectorMA( RefEnt.origin, Stickies[i].offset[0], axis, RefEnt.origin );
		VectorCopy( RefEnt.origin, RefEnt.angles );
		axis[0] = matrix.matrix[0][1];
		axis[1] = matrix.matrix[1][1];
		axis[2] = matrix.matrix[2][1];
		VectorMA( RefEnt.origin, Stickies[i].offset[1], axis, RefEnt.origin );
		axis[0] = matrix.matrix[0][2];
		axis[1] = matrix.matrix[1][2];
		axis[2] = matrix.matrix[2][2];
		VectorMA( RefEnt.origin, Stickies[i].offset[2], axis, RefEnt.origin );
		VectorCopy( RefEnt.origin, RefEnt.oldorigin);
		// Make it stick right out from the center of the bone
		VectorSubtract( RefEnt.origin, RefEnt.angles, RefEnt.angles );
		VectorNormalize( RefEnt.angles );
		vectoangles( RefEnt.angles, RefEnt.angles );
		RefEnt.angles[1] -= 90;
		AnglesToAxis( RefEnt.angles, RefEnt.axis );
		*/
		// Didn't work right with MatrixMultiply and AxisCopy. Maybe it couldn't adress the fields as expected with the typecasts... - Commando.DK, 2013-07-07 09:06
		/*
		RefEnt.axis[0][0] = matrix.matrix[0][0];
		RefEnt.axis[0][1] = matrix.matrix[1][0];
		RefEnt.axis[0][2] = matrix.matrix[2][0];
		RefEnt.axis[1][0] = matrix.matrix[0][1];
		RefEnt.axis[1][1] = matrix.matrix[1][1];
		RefEnt.axis[1][2] = matrix.matrix[2][1];
		RefEnt.axis[2][0] = matrix.matrix[0][2];
		RefEnt.axis[2][1] = matrix.matrix[1][2];
		RefEnt.axis[2][2] = matrix.matrix[2][2];
		VectorMA( RefEnt.origin, Stickies[i].offset[0], RefEnt.axis[0], RefEnt.origin );
		VectorMA( RefEnt.origin, Stickies[i].offset[1], RefEnt.axis[1], RefEnt.origin );
		VectorMA( RefEnt.origin, Stickies[i].offset[2], RefEnt.axis[2], RefEnt.origin );
		// Apply the angles of the knife on the current axis of the limb
		MatrixMultiply( RefEnt.axis, Stickies[i].axis, (vec3_t*)matrix.matrix );
		AxisCopy( (vec3_t*)matrix.matrix, RefEnt.axis );
		//VectorScale( matrix.matrix[0], -1.0f, RefEnt.axis[0] );
		//VectorScale( matrix.matrix[1], -1.0f, RefEnt.axis[1] );
		//VectorCopy ( matrix.matrix[2], RefEnt.axis[2] );
		*/
		axis[0] = matrix.matrix[0][0];
		axis[1] = matrix.matrix[1][0];
		axis[2] = matrix.matrix[2][0];
		VectorScale		  ( axis, Stickies[i].axis[0][0], RefEnt.axis[0] );
		VectorScale		  ( axis, Stickies[i].axis[1][0], RefEnt.axis[1] );
		VectorScale		  ( axis, Stickies[i].axis[2][0], RefEnt.axis[2] );
		VectorMA( RefEnt.origin, Stickies[i].offset[0], axis, RefEnt.origin );
		axis[0] = matrix.matrix[0][1];
		axis[1] = matrix.matrix[1][1];
		axis[2] = matrix.matrix[2][1];
		VectorMA( RefEnt.axis[0], Stickies[i].axis[0][1], axis, RefEnt.axis[0] );
		VectorMA( RefEnt.axis[1], Stickies[i].axis[1][1], axis, RefEnt.axis[1] );
		VectorMA( RefEnt.axis[2], Stickies[i].axis[2][1], axis, RefEnt.axis[2] );
		VectorMA( RefEnt.origin, Stickies[i].offset[1], axis, RefEnt.origin );
		axis[0] = matrix.matrix[0][2];
		axis[1] = matrix.matrix[1][2];
		axis[2] = matrix.matrix[2][2];
		VectorMA( RefEnt.axis[0], Stickies[i].axis[0][2], axis, RefEnt.axis[0] );
		VectorMA( RefEnt.axis[1], Stickies[i].axis[1][2], axis, RefEnt.axis[1] );
		VectorMA( RefEnt.axis[2], Stickies[i].axis[2][2], axis, RefEnt.axis[2] );
		VectorMA( RefEnt.origin, Stickies[i].offset[2], axis, RefEnt.origin );
/*
if ( cg_gun_x.integer & 2 )
	VectorInverse( RefEnt.axis[0] );
if ( cg_gun_y.integer & 2 )
	VectorInverse( RefEnt.axis[1] );
if ( cg_gun_z.integer & 2 )
	VectorInverse( RefEnt.axis[2] );
*/
		CG_ScaleModelAxis( &RefEnt );
		// tmp could also be used to adjust the dept of the knife now

/*
if ( cg_sticky.integer & 4 )
{
Com_Printf( " lerpOrigin: %0.2f %0.2f %0.2f\n", cent->lerpOrigin[0], cent->lerpOrigin[1], cent->lerpOrigin[2] );
Com_Printf( " RefEnt.origin: %0.2f %0.2f %0.2f\n", RefEnt.origin[0], RefEnt.origin[1], RefEnt.origin[2] );
trap_Cvar_Set( "cg_sticky", va("%i", cg_sticky.integer & ~4) );
}
*/

		VectorCopy( weaponParseInfo[WP_KNIFE].mScaleAxis, RefEnt.modelScale );

		RefEnt.reType = RT_MODEL;
		RefEnt.ghoul2 = cg_weapons[ WP_KNIFE ].weaponG2Model;
		//RefEnt->hModel = modelIndex;
		//RefEnt.customShader = shader;		// blood?
		RefEnt.radius = 64;

		if ( cent->currentState.number == cg.snap->ps.clientNum && !cg.renderingThirdPerson )
			RefEnt.renderfx = RF_THIRD_PERSON;

		RefEnt.shaderRGBA[0] = 255;
		RefEnt.shaderRGBA[1] = 255;
		RefEnt.shaderRGBA[2] = 255;
		RefEnt.shaderRGBA[3] = 255;

		trap_R_AddRefEntityToScene( &RefEnt );
	}
}


/*
// Trace against Ghoul2 model of a specific player. - Commando.DK, 2011-03-16 13:42
void CG_SinglePlayerTrace( G2Trace_t *G2Trace, centity_t *cent, const vec3_t start, const vec3_t end )
{
	gender_t		gender = cgs.clientinfo[cg_entities-cent].identity->mCharacter->gender;
	bodyInfo_t*		body = cent->currentState.eType == ET_PLAYER ? &cgs.clientinfo[ cent->currentState.clientNum ].body : bg_corpses[cent->miscIndex-1];

	G2Trace[0].mEntityNum = -1;

	BG_SetAnimLegs( cg.hitModel[gender], &cent->currentState, body, gender, 0 );
	BG_SetAnimTorso( cg.hitModel[gender], &cent->currentState, body, gender, 0 );
	BG_SetBodyAngles
	 BG_SetGhoul2Angles( cg.hitModel[gender], body );

	trap_G2API_CollisionDetect ( G2Trace, cg.hitModel[gender], *body->bones, cent->lerpOrigin, cg.time, cent->currentState.number, start, end, vec3_identity, 0, 2 );}
*/
