---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 10:49:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 47 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1159 |
| Sample Rate | 19.32/sec |
| Health Score | 1208% |
| Threads | 14 |
| Allocations | 725 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 1387 |
| Sample Rate | 23.12/sec |
| Health Score | 1445% |
| Threads | 17 |
| Allocations | 763 |

<details>
<summary>CPU Timeline (2 unique values: 47-64 cores)</summary>

```
1796831137 47
1796831142 47
1796831147 47
1796831152 47
1796831157 47
1796831162 47
1796831167 47
1796831172 47
1796831177 47
1796831182 47
1796831187 47
1796831192 47
1796831197 47
1796831202 47
1796831207 47
1796831212 47
1796831217 47
1796831222 47
1796831227 47
1796831232 64
```
</details>

---

