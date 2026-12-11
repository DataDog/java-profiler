---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 05:53:23 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 132 |
| Sample Rate | 2.20/sec |
| Health Score | 138% |
| Threads | 12 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 16 |

<details>
<summary>CPU Timeline (3 unique values: 30-54 cores)</summary>

```
1796986174 30
1796986179 30
1796986184 30
1796986189 30
1796986194 30
1796986199 30
1796986204 30
1796986209 30
1796986214 30
1796986219 51
1796986224 51
1796986229 51
1796986234 51
1796986239 51
1796986244 51
1796986249 51
1796986254 54
1796986259 54
1796986264 54
1796986269 54
```
</details>

---

