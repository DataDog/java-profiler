---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-08 19:44:09 EST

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
| CPU Cores (start) | 50 |
| CPU Cores (end) | 61 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 6 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (3 unique values: 50-61 cores)</summary>

```
1796776703 50
1796776708 50
1796776713 50
1796776718 50
1796776723 50
1796776728 50
1796776733 50
1796776738 52
1796776743 52
1796776748 52
1796776753 52
1796776758 52
1796776763 52
1796776768 52
1796776773 52
1796776778 52
1796776783 52
1796776788 52
1796776793 52
1796776798 52
```
</details>

---

