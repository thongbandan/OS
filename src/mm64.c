/*
 * Copyright (C) 2026 pdnguyen of HCMC University of Technology VNU-HCM
 */

/* LamiaAtrium release
 * Source Code License Grant: The authors hereby grant to Licensee
 * personal permission to use and modify the Licensed Source Code
 * for the sole purpose of studying while attending the course CO2018.
 */

/*
 * PAGING based Memory Management
 * Memory management unit mm/mm.c
 */

#include "mm64.h"
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <pthread.h>
#include <pthread.h>

#if defined(MM64)

static pthread_mutex_t mem_lock = PTHREAD_MUTEX_INITIALIZER;
static addr_t* get_pte_ptr(struct mm_struct *mm, addr_t pgn) {
    addr_t pgd_i, p4d_i, pud_i, pmd_i, pt_i;
    get_pd_from_pagenum(pgn, &pgd_i, &p4d_i, &pud_i, &pmd_i, &pt_i);

    if (!mm->pgd) return NULL;

    addr_t *pgd_table = mm->pgd; 

    if (pgd_table[pgd_i] == 0)
        pgd_table[pgd_i] = (addr_t)calloc(512, sizeof(addr_t));
    addr_t *p4d = (addr_t *)pgd_table[pgd_i];

    if (p4d[p4d_i] == 0)
        p4d[p4d_i] = (addr_t)calloc(512, sizeof(addr_t));
    addr_t *pud = (addr_t *)p4d[p4d_i];

    if (pud[pud_i] == 0)
        pud[pud_i] = (addr_t)calloc(512, sizeof(addr_t));
    addr_t *pmd = (addr_t *)pud[pud_i];

    if (pmd[pmd_i] == 0)
        pmd[pmd_i] = (addr_t)calloc(512, sizeof(addr_t));
    addr_t *pt = (addr_t *)pmd[pmd_i];

    return &pt[pt_i];
}
/*
 * init_pte - Initialize PTE entry
 */
int init_pte(addr_t *pte,
             int pre,    // present
             addr_t fpn,    // FPN
             int drt,    // dirty
             int swp,    // swap
             int swptyp, // swap type
             addr_t swpoff) // swap offset
{
  if (pre != 0) {
    if (swp == 0) { // Non swap ~ page online
      if (fpn == 0)
        return -1;  // Invalid setting

      /* Valid setting with FPN */
      SETBIT(*pte, PAGING_PTE_PRESENT_MASK);
      CLRBIT(*pte, PAGING_PTE_SWAPPED_MASK);
      CLRBIT(*pte, PAGING_PTE_DIRTY_MASK);

      SETVAL(*pte, fpn, PAGING_PTE_FPN_MASK, PAGING_PTE_FPN_LOBIT);
    }
    else
    { // page swapped
      SETBIT(*pte, PAGING_PTE_PRESENT_MASK);
      SETBIT(*pte, PAGING_PTE_SWAPPED_MASK);
      CLRBIT(*pte, PAGING_PTE_DIRTY_MASK);

      SETVAL(*pte, swptyp, PAGING_PTE_SWPTYP_MASK, PAGING_PTE_SWPTYP_LOBIT);
      SETVAL(*pte, swpoff, PAGING_PTE_SWPOFF_MASK, PAGING_PTE_SWPOFF_LOBIT);
    }
  }

  return 0;
}


/*
 * get_pd_from_address - Parse address to 5 page directory level
 * @pgn   : pagenumer
 * @pgd   : page global directory
 * @p4d   : page level directory
 * @pud   : page upper directory
 * @pmd   : page middle directory
 * @pt    : page table 
 */
int get_pd_from_address(addr_t addr, addr_t* pgd, addr_t* p4d, addr_t* pud, addr_t* pmd, addr_t* pt)
{
	/* Extract page direactories */
	*pgd = (addr&PAGING64_ADDR_PGD_MASK)>>PAGING64_ADDR_PGD_LOBIT;
	*p4d = (addr&PAGING64_ADDR_P4D_MASK)>>PAGING64_ADDR_P4D_LOBIT;
	*pud = (addr&PAGING64_ADDR_PUD_MASK)>>PAGING64_ADDR_PUD_LOBIT;
	*pmd = (addr&PAGING64_ADDR_PMD_MASK)>>PAGING64_ADDR_PMD_LOBIT;
	*pt = (addr&PAGING64_ADDR_PT_MASK)>>PAGING64_ADDR_PT_LOBIT;

	return 0;
}

/*
 * get_pd_from_pagenum - Parse page number to 5 page directory level
 * @pgn   : pagenumer
 * @pgd   : page global directory
 * @p4d   : page level directory
 * @pud   : page upper directory
 * @pmd   : page middle directory
 * @pt    : page table 
 */
int get_pd_from_pagenum(addr_t pgn, addr_t* pgd, addr_t* p4d, addr_t* pud, addr_t* pmd, addr_t* pt)
{
	/* Shift the address to get page num and perform the mapping*/
	return get_pd_from_address(pgn << PAGING64_ADDR_PT_SHIFT,
                         pgd,p4d,pud,pmd,pt);
}


/*
 * pte_set_swap - Set PTE entry for swapped page
 * @pte    : target page table entry (PTE)
 * @swptyp : swap type
 * @swpoff : swap offset
 */
int pte_set_swap(struct pcb_t *caller, addr_t pgn, int swptyp, addr_t swpoff)
{
  addr_t *pte;
  addr_t pgd=0;
  addr_t p4d=0;
  addr_t pud=0;
  addr_t pmd=0;
  addr_t pt=0;
		
#ifdef MM64	
  /* Get value from the system */
  get_pd_from_pagenum(pgn, &pgd, &p4d, &pud, &pmd, &pt);
  pte = get_pte_ptr(caller->krnl->mm, pgn);
#else
  pte = &krnl->mm->pgd[pgn];
#endif
  if(!pte) return -1;
	
  SETBIT(*pte, PAGING_PTE_PRESENT_MASK);
  SETBIT(*pte, PAGING_PTE_SWAPPED_MASK);

  SETVAL(*pte, swptyp, PAGING_PTE_SWPTYP_MASK, PAGING_PTE_SWPTYP_LOBIT);
  SETVAL(*pte, swpoff, PAGING_PTE_SWPOFF_MASK, PAGING_PTE_SWPOFF_LOBIT);

  return 0;
}

/*
 * pte_set_fpn - Set PTE entry for on-line page
 * @pte   : target page table entry (PTE)
 * @fpn   : frame page number (FPN)
 */
int pte_set_fpn(struct pcb_t *caller, addr_t pgn, addr_t fpn)
{
  addr_t *pte;
  addr_t pgd=0;
  addr_t p4d=0;
  addr_t pud=0;
  addr_t pmd=0;
  addr_t pt=0;
		
#ifdef MM64	
  /* Get value from the system */
  get_pd_from_pagenum(pgn, &pgd, &p4d, &pud, &pmd, &pt);
  pte = get_pte_ptr(caller->krnl->mm, pgn);
#else
  pte = &krnl->mm->pgd[pgn];
#endif
  if(!pte) return -1;

  SETBIT(*pte, PAGING_PTE_PRESENT_MASK);
  CLRBIT(*pte, PAGING_PTE_SWAPPED_MASK);

  SETVAL(*pte, fpn, PAGING_PTE_FPN_MASK, PAGING_PTE_FPN_LOBIT);

  return 0;
}


/* Get PTE page table entry
 * @caller : caller
 * @pgn    : page number
 * @ret    : page table entry
 **/
uint32_t pte_get_entry(struct pcb_t *caller, addr_t pgn)
{
  uint32_t pte = 0;
  addr_t pgd=0;
  addr_t p4d=0;
  addr_t pud=0;
  addr_t pmd=0;
  addr_t pt=0;
		
  get_pd_from_pagenum(pgn, &pgd, &p4d, &pud, &pmd, &pt);
  addr_t *pte_ptr = get_pte_ptr(caller->krnl->mm, pgn);
  if(pte_ptr) pte = (uint32_t)(*pte_ptr);
		
  return pte;
}

/* Set PTE page table entry
 * @caller : caller
 * @pgn    : page number
 * @ret    : page table entry
 **/
int pte_set_entry(struct pcb_t *caller, addr_t pgn, uint32_t pte_val)
{
	struct krnl_t *krnl = caller->krnl;
	addr_t *pte = get_pte_ptr(krnl->mm, pgn);
    if(pte) *pte = pte_val;
		
	return 0;
}


/*
 * vmap_pgd_memset - map a range of page at aligned address
 */
int vmap_pgd_memset(struct pcb_t *caller,           // process call
                    addr_t addr,                       // start address which is aligned to pagesz
                    int pgnum)                      // num of mapping page
{
  /* memset the page table with given pattern */
  uint64_t pattern = 0xdeadbeef;
  addr_t pgn_start = addr / PAGING_PAGESZ;
  for (int i = 0; i < pgnum; i++) {
      addr_t* pte = get_pte_ptr(caller->krnl->mm, pgn_start + i);
      if (pte) *pte = pattern;
  }

  return 0;
}

/*
 * vmap_page_range - map a range of page at aligned address
 */
addr_t vmap_page_range(struct pcb_t *caller,           // process call
                    addr_t addr,                       // start address which is aligned to pagesz
                    int pgnum,                      // num of mapping page
                    struct framephy_struct *frames, // list of the mapped frames
                    struct vm_rg_struct *ret_rg)    // return mapped region, the real mapped fp
{
  ret_rg->rg_start = addr;
  ret_rg->rg_end = addr + pgnum * PAGING_PAGESZ;

  struct framephy_struct *fpit = frames;
  addr_t pgn;
  int pgit = 0;
  for(pgit = 0; pgit < pgnum; pgit++) {
      if(fpit == NULL) break;
      pgn = (addr + pgit * PAGING_PAGESZ) / PAGING_PAGESZ;
      pte_set_fpn(caller, pgn, fpit->fpn);
      enlist_pgn_node(&caller->krnl->mm->fifo_pgn, pgn);
      fpit = fpit->fp_next;
  }

  return 0;
}

/*
 * alloc_pages_range - allocate req_pgnum of frame in ram
 * @caller    : caller
 * @req_pgnum : request page num
 * @frm_lst   : frame list
 */

addr_t alloc_pages_range(struct pcb_t *caller, int req_pgnum, struct framephy_struct **frm_lst)
{
  addr_t fpn;
  struct framephy_struct *head = NULL;
  struct framephy_struct *tail = NULL;
  struct mm_struct *mm = caller->krnl->mm;

  for (int pgit = 0; pgit < req_pgnum; pgit++)
  {
    pthread_mutex_lock(&mem_lock);
    int is_free = MEMPHY_get_freefp(caller->krnl->mram, &fpn);
    pthread_mutex_unlock(&mem_lock);

    if (is_free != 0) 
    {
      struct pgn_t *vic_node = mm->fifo_pgn;
      if (vic_node == NULL) {
          *frm_lst = head;
          return -3000; 
      }
      
      addr_t vic_pgn = vic_node->pgn;
      mm->fifo_pgn = vic_node->pg_next;
      free(vic_node);

      uint32_t vic_pte = pte_get_entry(caller, vic_pgn);
      addr_t vic_fpn = GETVAL(vic_pte, PAGING_PTE_FPN_MASK, PAGING_PTE_FPN_LOBIT);

      addr_t swp_fpn;
      pthread_mutex_lock(&mem_lock);
      int swp_free = MEMPHY_get_freefp(caller->krnl->active_mswp, &swp_fpn);
      pthread_mutex_unlock(&mem_lock);
      
      if (swp_free != 0) {
          *frm_lst = head;
          return -3000; 
      }

      __swap_cp_page(caller->krnl->mram, vic_fpn, caller->krnl->active_mswp, swp_fpn);

      pte_set_swap(caller, vic_pgn, 0, swp_fpn);

      fpn = vic_fpn;
    }

    struct framephy_struct *newfp = malloc(sizeof(struct framephy_struct));
    newfp->fpn = fpn;
    newfp->fp_next = NULL;
    
    if (head == NULL) head = newfp;
    else tail->fp_next = newfp;
    tail = newfp;
  }
  
  *frm_lst = head;
  return 0;
}

/*
 * vm_map_ram - do the mapping all vm are to ram storage device
 * @caller    : caller
 * @astart    : vm area start
 * @aend      : vm area end
 * @mapstart  : start mapping point
 * @incpgnum  : number of mapped page
 * @ret_rg    : returned region
 */
addr_t vm_map_ram(struct pcb_t *caller, addr_t astart, addr_t aend, addr_t mapstart, int incpgnum, struct vm_rg_struct *ret_rg)
{
  struct framephy_struct *frm_lst = NULL;
  addr_t ret_alloc = 0;
  int pgnum = incpgnum;

  ret_alloc = alloc_pages_range(caller, pgnum, &frm_lst);

  if (ret_alloc < 0 && ret_alloc != -3000)
    return -1;

  if (ret_alloc == -3000)
  {
    return -1;
  }

  vmap_page_range(caller, mapstart, incpgnum, frm_lst, ret_rg);

  return 0;
}

/* Swap copy content page from source frame to destination frame
 * @mpsrc  : source memphy
 * @srcfpn : source physical page number (FPN)
 * @mpdst  : destination memphy
 * @dstfpn : destination physical page number (FPN)
 **/
int __swap_cp_page(struct memphy_struct *mpsrc, addr_t srcfpn,
                   struct memphy_struct *mpdst, addr_t dstfpn)
{
  int cellidx;
  addr_t addrsrc, addrdst;
  for (cellidx = 0; cellidx < PAGING_PAGESZ; cellidx++)
  {
    addrsrc = srcfpn * PAGING_PAGESZ + cellidx;
    addrdst = dstfpn * PAGING_PAGESZ + cellidx;

    BYTE data;
    MEMPHY_read(mpsrc, addrsrc, &data);
    MEMPHY_write(mpdst, addrdst, data);
  }

  return 0;
}

/*
 *Initialize a empty Memory Management instance
 * @mm:     self mm
 * @caller: mm owner
 */
int init_mm(struct mm_struct *mm, struct pcb_t *caller)
{
  struct vm_area_struct *vma0 = malloc(sizeof(struct vm_area_struct));

  /* init page table directory */
  mm->pgd = calloc(512, sizeof(addr_t));
  mm->p4d = NULL;
  mm->pud = NULL;
  mm->pmd = NULL;
  mm->pt = NULL;

  /* By default the owner comes with at least one vma */
  vma0->vm_id = 0;
  vma0->vm_start = 0;
  vma0->vm_end = vma0->vm_start;
  vma0->sbrk = vma0->vm_start;
  struct vm_rg_struct *first_rg = init_vm_rg(vma0->vm_start, vma0->vm_end);
  enlist_vm_rg_node(&vma0->vm_freerg_list, first_rg);

  vma0->vm_next = NULL;
  vma0->vm_mm = mm;

  mm->mmap = vma0;
  mm->fifo_pgn = NULL;

  return 0;
}

struct vm_rg_struct *init_vm_rg(addr_t rg_start, addr_t rg_end)
{
  struct vm_rg_struct *rgnode = malloc(sizeof(struct vm_rg_struct));

  rgnode->rg_start = rg_start;
  rgnode->rg_end = rg_end;
  rgnode->rg_next = NULL;

  return rgnode;
}

int enlist_vm_rg_node(struct vm_rg_struct **rglist, struct vm_rg_struct *rgnode)
{
  rgnode->rg_next = *rglist;
  *rglist = rgnode;

  return 0;
}

int enlist_pgn_node(struct pgn_t **plist, addr_t pgn)
{
  struct pgn_t *pnode = malloc(sizeof(struct pgn_t));

  pnode->pgn = pgn;
  pnode->pg_next = *plist;
  *plist = pnode;

  return 0;
}

int print_list_fp(struct framephy_struct *ifp)
{
  struct framephy_struct *fp = ifp;

  printf("print_list_fp: ");
  if (fp == NULL) { printf("NULL list\n"); return -1;}
  printf("\n");
  while (fp != NULL)
  {
    printf("fp[" FORMAT_ADDR "]\n", fp->fpn);
    fp = fp->fp_next;
  }
  printf("\n");
  return 0;
}

int print_list_rg(struct vm_rg_struct *irg)
{
  struct vm_rg_struct *rg = irg;

  printf("print_list_rg: ");
  if (rg == NULL) { printf("NULL list\n"); return -1; }
  printf("\n");
  while (rg != NULL)
  {
    printf("rg[" FORMAT_ADDR "->"  FORMAT_ADDR "]\n", rg->rg_start, rg->rg_end);
    rg = rg->rg_next;
  }
  printf("\n");
  return 0;
}

int print_list_vma(struct vm_area_struct *ivma)
{
  struct vm_area_struct *vma = ivma;

  printf("print_list_vma: ");
  if (vma == NULL) { printf("NULL list\n"); return -1; }
  printf("\n");
  while (vma != NULL)
  {
    printf("va[" FORMAT_ADDR "->" FORMAT_ADDR "]\n", vma->vm_start, vma->vm_end);
    vma = vma->vm_next;
  }
  printf("\n");
  return 0;
}

int print_list_pgn(struct pgn_t *ip)
{
  printf("print_list_pgn: ");
  if (ip == NULL) { printf("NULL list\n"); return -1; }
  printf("\n");
  while (ip != NULL)
  {
    printf("va[" FORMAT_ADDR "]-\n", ip->pgn);
    ip = ip->pg_next;
  }
  printf("n");
  return 0;
}

int print_pgtbl(struct pcb_t *caller, addr_t start, addr_t end)
{
  struct mm_struct *mm = caller->krnl->mm;
  if (!mm || !mm->pgd) return -1;

  printf("print_pgtbl:\n");

  addr_t pgn_start = start / PAGING_PAGESZ;
  addr_t pgn_end = end / PAGING_PAGESZ;
  addr_t *pgd_tbl = (addr_t *)mm->pgd;

  addr_t pgd_idx = (start & PAGING64_ADDR_PGD_MASK) >> PAGING64_ADDR_PGD_LOBIT;

  addr_t header_p4d = 0;
  addr_t header_pud = 0;
  addr_t header_pmd = 0;

  if (pgd_tbl[pgd_idx] != 0) {
      header_p4d = pgd_tbl[pgd_idx];
      addr_t *p4d_tbl = (addr_t *)header_p4d;
      
      addr_t p4d_idx = (start & PAGING64_ADDR_P4D_MASK) >> PAGING64_ADDR_P4D_LOBIT;
      if (p4d_tbl[p4d_idx] != 0) {
          header_pud = p4d_tbl[p4d_idx];
          addr_t *pud_tbl = (addr_t *)header_pud;
          
          addr_t pud_idx = (start & PAGING64_ADDR_PUD_MASK) >> PAGING64_ADDR_PUD_LOBIT;
          if (pud_tbl[pud_idx] != 0) {
              header_pmd = pud_tbl[pud_idx];
          }
      }
  }

  printf(" PDG=%lx P4g=%lx PUD=%lx PMD=%lx\n",
         (unsigned long)mm->pgd,
         (unsigned long)header_p4d,
         (unsigned long)header_pud,
         (unsigned long)header_pmd);

  for (int pgd_i = 0; pgd_i < 512; pgd_i++) {
      if (pgd_tbl[pgd_i] == 0) continue;
      addr_t *p4d_t = (addr_t *)pgd_tbl[pgd_i];

      for (int p4d_i = 0; p4d_i < 512; p4d_i++) {
          if (p4d_t[p4d_i] == 0) continue;
          addr_t *pud_t = (addr_t *)p4d_t[p4d_i];

          for (int pud_i = 0; pud_i < 512; pud_i++) {
              if (pud_t[pud_i] == 0) continue;
              addr_t *pmd_t = (addr_t *)pud_t[pud_i];

              for (int pmd_i = 0; pmd_i < 512; pmd_i++) {
                  if (pmd_t[pmd_i] == 0) continue;
                  addr_t *pt_tbl = (addr_t *)pmd_t[pmd_i];

                  for (int pt_i = 0; pt_i < 512; pt_i++) {
                      if (pt_tbl[pt_i] == 0) continue;

                      addr_t pgn = ((addr_t)pgd_i << 36) | 
                                   ((addr_t)p4d_i << 27) | 
                                   ((addr_t)pud_i << 18) | 
                                   ((addr_t)pmd_i << 9)  | 
                                   (addr_t)pt_i;

                      if (pgn >= pgn_start && pgn <= pgn_end) {
                          printf("   PGN=%lu -> PTE_VAL=%08lx\n", 
                                 (unsigned long)pgn, 
                                 (unsigned long)pt_tbl[pt_i]);
                      }
                  }
              }
          }
      }
  }

  return 0;
}

struct mm_struct *get_proc_mm(struct pcb_t *caller)
{
    if (caller == NULL || caller->krnl == NULL) {
        return NULL;
    }
    return caller->krnl->mm;
}

#endif  //def MM64