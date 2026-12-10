---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 11:08:22 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 70 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 141 |
| Sample Rate | 2.35/sec |
| Health Score | 147% |
| Threads | 11 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 22 |
| Sample Rate | 0.37/sec |
| Health Score | 23% |
| Threads | 12 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (2 unique values: 68-70 cores)</summary>

```
1796918556 70
1796918561 70
1796918566 70
1796918571 70
1796918576 70
1796918581 70
1796918586 70
1796918591 70
1796918596 70
1796918601 70
1796918606 70
1796918611 70
1796918617 70
1796918622 70
1796918627 70
1796918632 70
1796918637 70
1796918642 68
1796918647 68
1796918652 68
```
</details>

---

