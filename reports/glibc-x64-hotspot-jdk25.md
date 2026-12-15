---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-15 11:16:37 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 67 |
| Sample Rate | 1.12/sec |
| Health Score | 70% |
| Threads | 8 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 5 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 56-65 cores)</summary>

```
1797351094 61
1797351099 61
1797351104 61
1797351109 61
1797351114 61
1797351119 61
1797351124 63
1797351129 63
1797351134 65
1797351139 65
1797351144 56
1797351149 56
1797351154 56
1797351159 56
1797351164 56
1797351169 56
1797351174 56
1797351179 56
1797351184 56
1797351189 56
```
</details>

---

