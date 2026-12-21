---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-20 20:34:29 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 77 |
| CPU Cores (end) | 66 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 132 |
| Sample Rate | 2.20/sec |
| Health Score | 138% |
| Threads | 11 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 66-77 cores)</summary>

```
1797816566 77
1797816571 77
1797816576 77
1797816581 68
1797816586 68
1797816591 68
1797816596 68
1797816601 68
1797816606 66
1797816611 66
1797816616 66
1797816621 66
1797816626 66
1797816631 66
1797816636 66
1797816641 66
1797816646 66
1797816651 66
1797816656 66
1797816661 66
```
</details>

---

